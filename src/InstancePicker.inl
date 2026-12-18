// Included inside GakuSRM's anonymous namespace. Unity calls run on Tick only.
namespace Picker
{
    struct Ray { Vec3 origin, direction; };
    struct Bounds { Vec3 center, extents; };
    struct Target {
        int id;
        std::string name;
        bool operator==(const Target&) const = default;
    };
    struct Hit { Target target; float t; bool approximate; };
    std::vector<Hit> hits;
    size_t index = 0;
    std::vector<Target> hidden;
    std::string status;
    std::mutex statusMutex;
    void Report(std::string s)
    {
        Log("[Pick] %s", s.c_str());
        std::lock_guard<std::mutex> guard(statusMutex);
        status = std::move(s);
    }

    void *rayMethod{}, *rendererType{}, *filterType{}, *boundsMethod{}, *enabledMethod{},
         *ownerMethod{}, *meshMethod{}, *readable{}, *vertices{}, *triangles{},
         *inversePoint{}, *inverseVector{}, *unbox{}, *visibleMethod{}, *screenWidth{},
         *screenHeight{}, *pixelRect{}, *forceOff{};
    void Bind(void* image, HMODULE module)
    {
        auto cls = [&](const char* n){ return g_api.classFromName(image,"UnityEngine",n); };
        auto method = [](void* c,const char* n,int count=0) -> void* {
            return c ? g_api.methodFromName(c,n,count) : nullptr;
        };
        auto type = [](void* c) -> void* {
            return c ? g_api.typeObject(g_api.classType(c)) : nullptr;
        };
        void* r = cls("Renderer");
        void* m = cls("Mesh");
        rendererType = type(r);
        filterType = type(cls("MeshFilter"));
        rayMethod = method(g_cameraClass,"ScreenPointToRay",1);
        pixelRect = method(g_cameraClass,"get_pixelRect");
        screenWidth = method(cls("Screen"),"get_width");
        screenHeight = method(cls("Screen"),"get_height");
        boundsMethod = method(r,"get_bounds");
        enabledMethod = method(r,"get_enabled");
        forceOff = method(r,"get_forceRenderingOff");
        visibleMethod = method(r,"get_isVisible");
        ownerMethod = method(cls("Component"),"get_gameObject");
        meshMethod = method(cls("MeshFilter"),"get_sharedMesh");
        readable = method(m,"get_isReadable");
        vertices = method(m,"get_vertices");
        triangles = method(m,"get_triangles");
        inversePoint = method(g_transformClass,"InverseTransformPoint",1);
        inverseVector = method(g_transformClass,"InverseTransformVector",1);
        unbox = reinterpret_cast<void*>(GetProcAddress(module,"il2cpp_object_unbox"));
    }

    template<class T>
    bool Read(void* obj,void* method,T& out,void** args=nullptr)
    {
        void* boxed = Invoke(obj,method,args);
        if (!boxed || !unbox) return false;
        void* value = reinterpret_cast<void*(*)(void*)>(unbox)(boxed);
        if (!value) return false;
        memcpy(&out,value,sizeof(T));
        return true;
    }
    template<class F>
    void Each(void* type,F visit)
    {
        if (!type || !g_api.findAll) return;
        bool inactive = false;
        void* args[] = {type,&inactive};
        void* array = Invoke(nullptr,g_api.findAll,args);
        if (!array) return;
        auto data = reinterpret_cast<void**>(static_cast<char*>(array)+0x20);
        const auto count = g_api.arrayLength(array);
        for (uintptr_t i=0;i<count;++i) {
            if (!data[i]) continue;
            if (void* go=Invoke(data[i],ownerMethod,nullptr)) visit(data[i],go);
        }
    }
    bool Slab(float o,float d,float c,float e,float& lo,float& hi)
    {
        if (d > -1e-8f && d < 1e-8f) return o>=c-e && o<=c+e;
        float a=(c-e-o)/d, b=(c+e-o)/d;
        if (a>b) std::swap(a,b);
        if (a>lo) lo=a;
        if (b<hi) hi=b;
        return lo<=hi;
    }
    bool Box(Ray r,Bounds b,float& t)
    {
        t=0;
        float end=1e30f;
        auto o=r.origin,d=r.direction,c=b.center,e=b.extents;
        return Slab(o.x,d.x,c.x,e.x,t,end) && Slab(o.y,d.y,c.y,e.y,t,end)
            && Slab(o.z,d.z,c.z,e.z,t,end);
    }
    Vec3 Sub(Vec3 a,Vec3 b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
    Vec3 Cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
    float Dot(Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
    bool Triangle(Ray r,Vec3 a,Vec3 b,Vec3 c,float& best)
    {
        Vec3 e=Sub(b,a), f=Sub(c,a), p=Cross(r.direction,f);
        float det=Dot(e,p);
        if (det>-1e-9f && det<1e-9f) return false;
        Vec3 s=Sub(r.origin,a), q=Cross(s,e);
        float u=Dot(s,p)/det, v=Dot(r.direction,q)/det, t=Dot(f,q)/det;
        if (!(u>=0 && v>=0 && u+v<=1 && t>=0 && t<best)) return false;
        best=t;
        return true;
    }
    // 0 = unreadable (keep bounds), -1 = confirmed miss, 1 = hit.
    int Refine(void* filter,void* tr,Ray r,float& distance)
    {
        if (!filter || !tr || !vertices || !triangles) return 0;
        void* mesh=Invoke(filter,meshMethod,nullptr);
        bool ok=false;
        if (!mesh || !Read(mesh,readable,ok) || !ok) return 0;
        Ray local{};
        void* a[]={&r.origin};
        void* b[]={&r.direction};
        if (!Read(tr,inversePoint,local.origin,a) || !Read(tr,inverseVector,local.direction,b)) return 0;
        void* verts=Invoke(mesh,vertices,nullptr);
        void* inds=Invoke(mesh,triangles,nullptr);
        if (!verts || !inds) return 0;
        auto v=reinterpret_cast<Vec3*>(static_cast<char*>(verts)+0x20);
        auto k=reinterpret_cast<unsigned*>(static_cast<char*>(inds)+0x20);
        auto nv=g_api.arrayLength(verts), ni=g_api.arrayLength(inds);
        float best=1e30f;
        bool hit=false;
        for (uintptr_t i=0;i+2<ni;i+=3) {
            if (k[i]>=nv || k[i+1]>=nv || k[i+2]>=nv) continue;
            hit |= Triangle(local,v[k[i]],v[k[i+1]],v[k[i+2]],best);
        }
        if (!hit) return -1;
        distance=best;
        return 1;
    }

    void Mark(Item& item)
    {
        if (!hits.empty() && hits[index].target.id==item.id && hits[index].target.name==item.name) {
            item.note = std::string(hits[index].approximate?"[点选·近似 ":"[点选·网格 ")+
                std::to_string(index+1)+"/"+std::to_string(hits.size())+"] "+item.note;
        }
    }
    void Select()
    {
        if (hits.empty()) { Report("未命中场景模型"); return; }
        const auto& h=hits[index];
        {
            std::lock_guard<std::mutex> lock(g_selectedMutex);
            g_selected.insert(h.target.id);
        }
        Report(std::to_string(index+1)+"/"+std::to_string(hits.size())+
            (h.approximate?" 近似 ":" 网格 ")+h.target.name+" #"+std::to_string(h.target.id));
    }

    using Objects=std::unordered_map<int,void*>;
    void Pick(float x,float y,const Objects& models)
    {
        hits.clear();
        index=0;
        int w=0,h=0;
        void* camera=Invoke(nullptr,g_cameraMain,nullptr);
        if (!camera || !rendererType || !rayMethod || !ownerMethod || !boundsMethod ||
            !Read(nullptr,screenWidth,w) || !Read(nullptr,screenHeight,h) || w<=0 || h<=0) {
            Report("主相机或点选接口不可用"); return;
        }
        Vec3 p{x*w,y*h,0};
        struct Rect { float x,y,w,h; } rect{};
        if (Read(camera,pixelRect,rect) && (p.x<rect.x || p.x>=rect.x+rect.w ||
            p.y<rect.y || p.y>=rect.y+rect.h)) { Report("光标在相机视口外"); return; }
        Ray ray{};
        void* args[]={&p};
        if (!Read(camera,rayMethod,ray,args)) { Report("无法生成射线"); return; }
        Objects filters;
        Each(filterType,[&](void* filter,void* go){ filters[GetId(go)]=filter; });
        std::map<int,Hit> nearest;
        Each(rendererType,[&](void* renderer,void* go){
            bool flag=false;
            if (!Read(renderer,enabledMethod,flag) || !flag) return;
            if (forceOff && Read(renderer,forceOff,flag) && flag) return;
            if (visibleMethod && Read(renderer,visibleMethod,flag) && !flag) return;
            Bounds bounds{};
            float t;
            if (!Read(renderer,boundsMethod,bounds) || !Box(ray,bounds,t)) return;
            void* tr=Invoke(go,g_getTransform,nullptr);
            void* owner=go;
            void* current=tr;
            int id=GetId(go);
            for (int level=0;level<64 && !models.count(id);++level) {
                current=current?Invoke(current,g_parent,nullptr):nullptr;
                if (!current) return;
                owner=Invoke(current,ownerMethod,nullptr);
                if (!owner) return;
                id=GetId(owner);
            }
            if (!models.count(id)) return;
            auto it=filters.find(GetId(go));
            int kind=it==filters.end()?0:Refine(it->second,tr,ray,t);
            if (kind<0 || !(t>=0 && t<1e30f)) return;
            auto old=nearest.find(id);
            if (old==nearest.end() || t<old->second.t)
                nearest[id]={{id,GetName(owner)},t,kind==0};
        });
        for (auto& entry:nearest) hits.push_back(entry.second);
        std::stable_sort(hits.begin(),hits.end(),[](const Hit& a,const Hit& b){return a.t<b.t;});
        Select();
    }

    enum Action { None, Click, Next, Toggle, Restore };
    struct Input { Action action=None; float x=0,y=0; bool ctrl=false; };
    Input Poll()
    {
        auto down=[](int key){return (GetAsyncKeyState(key)&0x8000)!=0;};
        Input in;
        in.ctrl=down(VK_CONTROL);
        static unsigned previous=0;
        unsigned keys=down(VK_RBUTTON) | (down('J')<<1) | (down('H')<<2) | (down('U')<<3);
        unsigned pressed=keys & ~previous;
        previous=keys;
        if (!in.ctrl || !pressed || down(VK_MENU)) return in;
        HWND window=GetForegroundWindow();
        DWORD pid=0;
        wchar_t cls[128]{};
        if (!window || !GetWindowThreadProcessId(window,&pid) || pid!=GetCurrentProcessId() ||
            !GetClassNameW(window,cls,128) || wcscmp(cls,L"UnityWndClass")!=0) return in;
        if (pressed&8) in.action=Restore;
        else if (pressed&4) in.action=Toggle;
        else if (pressed&2) in.action=Next;
        else if (pressed&1) {
            POINT pt{};
            RECT rc{};
            if (!GetCursorPos(&pt) || !ScreenToClient(window,&pt) ||
                !GetClientRect(window,&rc) || !PtInRect(&rc,pt)) return in;
            in.x=(pt.x+0.5f)/rc.right;
            in.y=1.f-(pt.y+0.5f)/rc.bottom;
            in.action=Click;
        }
        return in;
    }

    void Run(Input in,const std::vector<Item>& items,const std::vector<std::pair<int,void*>>& objects)
    {
        if (in.action==None) return;
        Objects models;
        std::set<int> blocked;
        for (size_t i=0;i<items.size();++i) {
            const auto& item=items[i];
            if (item.name.rfind("mdl_",0)!=0) continue;
            models.emplace(item.id,objects[i].second);
            if (item.protectedNode) blocked.insert(item.id);
        }
        auto valid=[&](const Target& target){
            auto it=models.find(target.id);
            return it!=models.end() && GetName(it->second)==target.name;
        };
        std::erase_if(hidden,[&](const Target& t){return !valid(t) || GetActive(models.at(t.id));});
        if (in.action==Click) { Pick(in.x,in.y,models); return; }
        if (in.action==Restore) {
            size_t count=0;
            for (auto& t:hidden) {
                void* obj=models.at(t.id);
                SetActive(obj,true);
                if (GetActive(obj)) ++count;
            }
            std::erase_if(hidden,[&](const Target& t){return GetActive(models.at(t.id));});
            Report("已恢复 "+std::to_string(count)+" 个模型");
            g_forceScan.store(true);
            return;
        }
        if (hits.empty()) { Report("请先 Ctrl + 右键点选"); return; }
        if (in.action==Next) index=(index+1)%hits.size();
        auto& t=hits[index].target;
        if (!valid(t)) { hits.clear(); Report("模型已失效，请重新点选"); return; }
        if (in.action==Next) { Select(); return; }
        void* obj=models.at(t.id);
        auto it=std::find(hidden.begin(),hidden.end(),t);
        bool show=it!=hidden.end();
        if (!show && !GetActive(obj)) { Report("模型已由场景隐藏"); return; }
        if (!show && blocked.count(t.id) && !g_ignoreProtection.load()) {
            Report("受保护，已跳过 "+t.name); return;
        }
        SetActive(obj,show);
        if (GetActive(obj)!=show) { Report("切换失败，请检查父节点"); return; }
        if (show) hidden.erase(it);
        else hidden.push_back(t);
        Report(std::string(show?"已显示 ":"已隐藏 ")+t.name+" #"+std::to_string(t.id));
        g_forceScan.store(true);
    }
}
