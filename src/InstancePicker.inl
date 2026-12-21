std::string JsonEscape(const std::string&);
// Included inside GakuSRM's anonymous namespace. Unity calls run on Tick only.
namespace Picker
{
#include "Silhouette.inl"
#include "StaticReadback.inl"
    struct Ray { Vec3 origin, direction; };
    struct Bounds { Vec3 center, extents; };
    std::string status;
    std::mutex statusMutex;
    void Report(std::string s)
    {
        Log("[Pick] %s", s.c_str());
        std::lock_guard<std::mutex> guard(statusMutex);
        status = std::move(s);
    }

    void *rootBone{},*skinMesh{};
    void *cameraRect{}, *targetTexture{}, *rendererType{}, *filterType{}, *boundsMethod{}, *enabledMethod{},
         *ownerMethod{}, *meshMethod{}, *readable{}, *vertices{}, *triangles{},
         *viewMatrix{}, *projection{}, *transformMatrix{}, *rendererMatrix{}, *staticBatch{}, *bake2{}, *visibleMethod{}, *screenWidth{},
         *screenHeight{}, *pixelRect{}, *forceOff{};
    void *setter{},*maskMethod{},*layerMethod{},*componentMethod{},*farMethod{},*nearMethod{};
    void *meshClass{}, *meshCtor{}, *bake{}, *destroy{};
    void* (*allocate)(void*){};
    void *coreModule{},*uiModule{},*baseModule{},*uguiModule{};
    HMODULE gameAssembly{};
    void BindStudio();
    void Bind(void* image, HMODULE module,void* ui,void* corlib,void* ugui)
    {
        uguiModule=ugui;coreModule=image;uiModule=ui;baseModule=corlib;gameAssembly=module;
        auto cls = [&](const char* n){ return g_api.classFromName(image,"UnityEngine",n); };
        auto method = [](void* c,const char* n,int count=0) -> void* {
            return c ? g_api.methodFromName(c,n,count) : nullptr;
        };
        auto type = [](void* c) -> void* {
            return c ? g_api.typeObject(g_api.classType(c)) : nullptr;
        };
        void* r = cls("Renderer");
        void* m = cls("Mesh");
        Readback::Bind(m,cls("GraphicsBuffer"),module);
        meshClass=m;
        meshCtor=method(m,".ctor");
        allocate=Resolve<decltype(allocate)>(module,"il2cpp_object_new");
        bake=Exact(module,cls("SkinnedMeshRenderer"),"BakeMesh",{"Mesh"});
        bake2=Exact(module,cls("SkinnedMeshRenderer"),"BakeMesh",{"Mesh","Boolean"});
        destroy=Exact(module,cls("Object"),"Destroy",{"Object"});
        rendererType = type(r);
        filterType = type(cls("MeshFilter"));
        cameraRect=method(g_cameraClass,"get_rect");
        targetTexture=method(g_cameraClass,"get_targetTexture");
        maskMethod=method(g_cameraClass,"get_cullingMask");
        nearMethod=method(g_cameraClass,"get_nearClipPlane");
        farMethod=method(g_cameraClass,"get_farClipPlane");
        layerMethod=method(g_api.gameObjectClass,"get_layer");
        componentMethod=Exact(module,g_api.gameObjectClass,"GetComponent",{"Type"});
        setter=method(r,"set_enabled",1);
        pixelRect = method(g_cameraClass,"get_pixelRect");
        screenWidth = method(cls("Screen"),"get_width");
        screenHeight = method(cls("Screen"),"get_height");
        boundsMethod = method(r,"get_bounds");
        enabledMethod = method(r,"get_enabled");
        forceOff = method(r,"get_forceRenderingOff");
        visibleMethod = method(r,"get_isVisible");
        ownerMethod = method(cls("Component"),"get_gameObject");
        meshMethod = method(cls("MeshFilter"),"get_sharedMesh");
        rootBone=method(cls("SkinnedMeshRenderer"),"get_rootBone");
        skinMesh=method(cls("SkinnedMeshRenderer"),"get_sharedMesh");
        readable = method(m,"get_isReadable");
        vertices = method(m,"get_vertices");
        triangles = method(m,"get_triangles");
        viewMatrix=method(g_cameraClass,"get_worldToCameraMatrix");
        projection=method(g_cameraClass,"get_projectionMatrix");
        transformMatrix=method(g_transformClass,"get_localToWorldMatrix");
        rendererMatrix=method(r,"get_localToWorldMatrix");
        staticBatch=method(r,"get_isPartOfStaticBatch");
        BindStudio();
        Log("[Pick] renderer=%p rect=%p view=%p projection=%p localToWorld=%p component=%p bake=%p enabled=%p",
            rendererType,cameraRect,viewMatrix,projection,transformMatrix,componentMethod,bake?bake:bake2,setter);
    }

    template<class F>
    bool Each(void* type,F visit)
    {
        if (!type || !g_api.findAll) return false;
        bool inactive = true;
        void* args[] = {type,&inactive};
        void* array = Invoke(nullptr,g_api.findAll,args);
        if (!array) return false;
        auto data = reinterpret_cast<void**>(static_cast<char*>(array)+0x20);
        const auto count = g_api.arrayLength(array);
        for (uintptr_t i=0;i<count;++i) {
            if (!data[i]) continue;
            if (void* go=Invoke(data[i],ownerMethod,nullptr)) visit(data[i],go);
        }
        return true;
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
    struct Geometry {
        Silhouette::Mesh native;
        std::vector<Silhouette::Face> faces;
        bool valid=false;
        const char* reason="missing geometry";
    };
    bool LoadTriangles(void* mesh,Silhouette::Mesh& dst) {
        bool ok=false;
        if(!mesh||!vertices||!triangles||(readable&&(!Value(mesh,readable,ok)||!ok)))return false;
        void* verts=Invoke(mesh,vertices,nullptr);
        if(!verts)return false;
        size_t nv=g_api.arrayLength(verts);
        if(!nv||nv>1000000)return false;
        auto v=reinterpret_cast<Vec3*>(static_cast<char*>(verts)+0x20);
        dst.vertices.assign(v,v+nv);
        void* inds=Invoke(mesh,triangles,nullptr);
        if(!inds)return false;
        size_t ni=g_api.arrayLength(inds);
        if(!ni||ni%3||ni>3000000)return false;
        auto k=reinterpret_cast<uint32_t*>(static_cast<char*>(inds)+0x20);
        dst.indices.assign(k,k+ni);
        return true;
    }
    bool LoadSkin(void* r,Silhouette::Mesh& dst,bool poseOnly=false,std::optional<Root>* cache=nullptr) {
        if(!aliveMethod||(!bake&&!bake2)||!meshClass||!meshCtor||!allocate||!destroy)return false;
        void* temp=cache&&*cache?(*cache)->get():nullptr;
        bool fresh=!temp;
        if(fresh)temp=allocate(meshClass);
        if(!temp)return false;
        if(fresh)Invoke(temp,meshCtor,nullptr);
        bool alive=false,scale=false;
        void* args[]={temp,&scale};
        if(!Value(nullptr,aliveMethod,alive,args)||!alive)return false;
        struct Cleanup {
            void* mesh;
            ~Cleanup(){if(!mesh)return;void* a[]={mesh};Invoke(nullptr,destroy,a);}
        } cleanup{temp};
        if(cache){
            if(fresh)cache->emplace(temp);
            cleanup.mesh=nullptr;
        }
        bool ok=false;
        // The contour child already inherits the renderer transform. Bake in local space.
        Invoke(r,bake2?bake2:bake,args,&ok);
        if(!ok)return false;
        if(poseOnly){
            void* a=Invoke(temp,vertices,nullptr);
            if(!a||g_api.arrayLength(a)!=dst.vertices.size())return false;
            memcpy(dst.vertices.data(),static_cast<char*>(a)+0x20,dst.vertices.size()*sizeof(Vec3));
            return true;
        }
        return LoadTriangles(temp,dst);
    }
    uint64_t serial=0;
    struct Entity {
        uint64_t generation=++serial,seenInScan=0;
        bool autoHidden=false,privateCopy=false;
        bool locked=false;
        Root root;
        std::string name,parent,label,type;
        Bounds bounds{};
        bool visible=false,hidden=false,enabled=false,active=false,blocked=false;
        explicit Entity(void* r):root(r){}
    };
    struct Hit { int id; float t; };
    std::map<int,Entity> entities;
    std::set<int> selected;
    std::vector<Hit> hits;
    std::vector<Hit> alternatives;
    size_t index{};
    void ForgetCandidates(){ hits.clear();alternatives.clear();index=0; }


    bool mode=false,drag=false;
    POINT start{},cursor{};
    int hover{};
    ULONGLONG scanned{},painted{};
    std::mutex bridge;
    std::vector<std::pair<std::string,int>> queue;
    std::string state=R"({"mode":false,"gameLine":true,"lineInfo":"实体描边 · 等待点选","items":[],"status":"等待 Unity 主线程"})";
    // Fold independently changing window and loader flags into the client's revision.
    uint64_t stateRevision=1;
    std::string State(uint64_t seen=0,bool monitor=false,unsigned warnings=0){
        std::lock_guard lock(bridge);
        const uint64_t revision=stateRevision*8+(warnings&3)*2+unsigned(monitor);
        if(seen==revision)return R"({"unchanged":true})";
        std::string result="{\"revision\":"+std::to_string(revision)+",\"monitor\":"+
            (monitor?"true":"false")+",\"keyWarnings\":"+std::to_string(warnings)+",";
        result.reserve(result.size()+state.size());
        result.append(state,1);
        return result;
    }
    bool Queue(const std::string& cmd,int target) {
        std::lock_guard lock(bridge);
        if(cmd.starts_with("prop")&&cmd.size()>7&&cmd[6]=='='&&!queue.empty()&&
           queue.back().second==target&&queue.back().first.compare(0,7,cmd,0,7)==0){
            queue.back().first=cmd;return true;
        }
        if(cmd.starts_with("frame:")&&!queue.empty()&&queue.back().second==target&&queue.back().first.starts_with("frame:")){
            queue.back().first=cmd;return true;
        }
        if(cmd.starts_with("delta:")&&!queue.empty()&&queue.back().second==target&&queue.back().first.starts_with("delta:")){
            queue.back().first=cmd;return true;
        }
        // Keep the original 32-command limit for ordinary work. Allow one
        // extra slot per recovery command without reordering user actions.
        if(queue.size()>=32){
            if(cmd!="multiEnd"&&cmd!="propEnd"&&cmd!="restore")return false;
            if(std::any_of(queue.begin()+32,queue.end(),[&](const auto& q){return q.first==cmd;}))
                return false;
        }
        queue.emplace_back(cmd,target);
        return true;
    }
    bool backgroundOn=false;
    std::string propState="null";
    int propCount=0;
    bool gpuPick=false;
    int pickFilter=0;
    bool Matches(const Entity& e){
        return !e.locked&&(!pickFilter||e.type==(pickFilter==1?"SkinnedMeshRenderer":"MeshRenderer"));
    }
    bool gameLine=true,muted=false;
    int opacity=100,lineWidth=33,pickRGB=0x39f3da,hoverRGB=0xffd265;
    bool Change(Entity&,bool,int,bool scenery=false);
#include "EditHistory.inl"
    int actorTarget=0,actorSource=0;
    std::string actorChoices="[]";
    bool actorHold=true,actorRelative=false;
    namespace Project { std::string State(); }
    namespace Ink { std::string State(); }
    int heldActors=0;
    int handleMode=0;
    bool worldSpace=false;
    float steps[3]{};
    std::string treeJson="[]";
    std::string lineInfo="实体描边 · 等待点选";
    extern int liveMode;
    std::string savedPaths;
    int saveToken=0;
    void Publish() {
        auto quote=[](const std::string& v){return "\""+JsonEscape(v)+"\"";};
        auto flag=[](bool v)->std::string{return v?"true":"false";};
        std::unordered_map<int,int> ranks;
        for(size_t i=0;i<alternatives.size();++i)ranks.emplace(alternatives[i].id,int(i)+1);
        std::string json="{\"mode\":"+flag(mode)+",\"gameLine\":"+flag(gameLine)+",\"actor\":"+std::to_string(actorTarget)+",\"ink\":"+Ink::State()+",\"actorSource\":"+std::to_string(actorSource)+",\"actorChoices\":"+actorChoices+",\"actorHold\":"+flag(actorHold)+",\"actorRelative\":"+flag(actorRelative)+",\"heldActors\":"+std::to_string(heldActors)+",\"actorParts\":"+Project::State()+",\"tree\":"+treeJson+",\"world\":"+flag(worldSpace)+",\"steps\":["+std::to_string(steps[0])+","+std::to_string(steps[1])+","+std::to_string(steps[2])+"],\"handleMode\":"+std::to_string(handleMode)+",\"backgroundOn\":"+flag(backgroundOn)+",\"transform\":"+propState+",\"propCount\":"+std::to_string(propCount)+",\"gpuPick\":"+flag(gpuPick)+",\"filter\":"+std::to_string(pickFilter)+",\"saveToken\":"+std::to_string(saveToken)+",\"paths\":"+quote(savedPaths)+",\"muted\":"+flag(muted)+",\"undo\":"+std::to_string(undo.size())+",\"redo\":"+std::to_string(redo.size())+",\"lineInfo\":"+quote(muted?"已暂时隐藏描边":lineInfo)+",\"liveMode\":"+std::to_string(liveMode)+",\"status\":"+quote(status)+",\"items\":[";
        bool first=true;
        for(auto& [id,e]:entities) {
            bool candidate=ranks.contains(id);
            if(!selected.contains(id) && !e.hidden&&!candidate&&!e.locked) continue;
            if(!first) json+=',';
            first=false;
            json+="{\"id\":"+std::to_string(id)+",\"name\":"+quote(e.name)+",\"label\":"+quote(e.label)
                +",\"parent\":"+quote(e.parent)+",\"type\":"+quote(e.type)+",\"hidden\":"+flag(e.hidden)
                +",\"selected\":"+flag(selected.contains(id))+",\"visible\":"+flag(e.visible)
                +",\"locked\":"+flag(e.locked)+",\"blocked\":"+flag(e.blocked)+",\"candidate\":"+flag(candidate)+",\"rank\":"+std::to_string(candidate?ranks.at(id):0)+"}";
        }
        json+="]}";
        std::lock_guard lock(bridge);
        if(state!=json){state.swap(json);++stateRevision;}
    }
#include "PickerViewport.inl"
    struct View {
        void* camera{};
        int w{},h{},mask=-1;
        float farZ=1e30f,nearZ=0;
        RECT client{};
        Silhouette::Matrix vp;
        Silhouette::Viewport rect{};
        bool canProject=false,uncertain=false;
        std::map<int,Geometry> geometry;
        bool explicitPick=false,gpuLoaded=false;
        int attempts=8;
        size_t transferLeft=24*1024*1024;
        size_t trianglesLeft=1200000;
        PixelRect viewport{};
        bool texture=false;
        std::vector<Hit> unknown;
        bool Open(HWND win) {
            camera=Invoke(nullptr,g_cameraMain,nullptr);
            if(!camera || !Value(nullptr,screenWidth,w) || !Value(nullptr,screenHeight,h) || w<=0 || h<=0) return false;
            Value(camera,maskMethod,mask);
            Value(camera,farMethod,farZ);
            Value(camera,nearMethod,nearZ);
            if(!win||!GetClientRect(win,&client)||client.right<=0||client.bottom<=0)return false;
            if(!Value(camera,pixelRect,viewport))viewport={0,0,float(w),float(h)};
            PixelRect normalized{};
            bool known=Value(camera,cameraRect,normalized);
            texture=targetTexture&&Invoke(camera,targetTexture,nullptr);
            if(!MapViewport(client.right,client.bottom,w,h,viewport,normalized,known,texture,rect))return false;
            Silhouette::Matrix v{},p{};
            canProject=Value(camera,viewMatrix,v)&&Value(camera,projection,p);
            if(canProject)vp=p*v;
            float ratio=std::abs(p.a[0])>1e-6f?std::abs(p.a[5]/p.a[0]):0;
            float tex=viewport.h>0?viewport.w/viewport.h:0;
            bool fit=FitLive(rect,client.right,client.bottom,ratio,tex,liveMode);
            static int lastW{},lastH{},lastCamera{},lastMode=-1;
            static bool lastFit{};
            int cid=GetId(camera);
            if(cid!=lastCamera||lastW!=client.right||lastH!=client.bottom||lastMode!=liveMode||lastFit!=fit){
                lastMode=liveMode;lastFit=fit;
                Log("[Pick] Live mode=%d fit=%d projection=%.4f textureAspect=%.4f",liveMode,int(fit),ratio,tex);
                lastCamera=cid;lastW=client.right;lastH=client.bottom;
                Log("[Pick] camera=%d texture=%d screen=%dx%d pixels=%.0f,%.0f %.0fx%.0f client=%dx%d mapped=%.1f,%.1f %.1fx%.1f",
                    cid,int(texture),w,h,viewport.x,viewport.y,viewport.w,viewport.h,lastW,lastH,rect.left,rect.top,rect.width,rect.height);
            }
            return true;
        }
        bool Cast(POINT pt,Ray& ray) {
            return ClientRay(vp,rect,pt,ray);
        }
        bool Project(Bounds b,RECT& out) {
            RECT box{client.right,client.bottom,0,0};
            for(int i=0;i<8;++i) {
                Vec3 p{b.center.x+(i&1?1:-1)*b.extents.x,b.center.y+(i&2?1:-1)*b.extents.y,
                       b.center.z+(i&4?1:-1)*b.extents.z};
                auto q=vp.mul({p.x,p.y,p.z,1});
                if(!Silhouette::Finite(q)||q.w<=1e-6f||q.z< -q.w||q.z>q.w)return false;
                LONG x=(LONG)std::clamp(rect.left+(1+q.x/q.w)*.5f*rect.width,-100000.f,100000.f);
                LONG y=(LONG)std::clamp(rect.top+(1-q.y/q.w)*.5f*rect.height,-100000.f,100000.f);
                box.left=std::min(box.left,x); box.top=std::min(box.top,y);
                box.right=std::max(box.right,x); box.bottom=std::max(box.bottom,y);
            }
            return IntersectRect(&out,&client,&box);
        }
    };
    void Update(Entity& e,void* r,int mask) {
        e.visible=e.enabled=e.active=false;
        if(!r || !Value(r,enabledMethod,e.enabled)) return;
        if(e.enabled) e.hidden=false; // the game or another plugin re-enabled it
        auto go=Invoke(r,ownerMethod,nullptr);
        if(!go || !(e.active=GetActive(go)) || !e.enabled) return;
        int layer=0;
        bool f=false;
        if(Value(go,layerMethod,layer) && (unsigned)layer<32 && !(unsigned(mask)&(1u<<layer))) return;
        if(forceOff && Value(r,forceOff,f) && f) return;
        if(visibleMethod && Value(r,visibleMethod,f) && !f) return;
        e.visible=Value(r,boundsMethod,e.bounds);
    }
    bool Scan(int mask) {
        // Mark in place so the common scan needs no temporary tree of every renderer.
        static uint64_t scanNumber=0;
        const auto pass=++scanNumber;
        auto begin=GetTickCount64();
        if(!Each(rendererType,[&](void* r,void* go){
            int id=GetId(r);
            if(!id) return;
            FrameObjects::Observe(id,r);
            auto it=entities.find(id);
            if(it!=entities.end() && it->second.root.get()!=r) {
                entities.erase(it);it=entities.end(); selected.erase(id); ForgetCandidates();
            }
            const bool fresh=it==entities.end();
            auto& e=fresh?entities.try_emplace(id,r).first->second:it->second;
            e.seenInScan=pass;
            Update(e,r,mask);
            if(!fresh && !selected.contains(id) && !e.hidden&&!e.locked) return;
            e.name=GetName(go);
            if(e.name=="GakuSRM.Picture"||e.name=="GakuSRM.WorldContour"){entities.erase(id);return;}
            e.parent=GetParentName(go);
            e.blocked=IsProtectedName(e.name) || IsProtectedName(e.parent);
            auto m=LiveNames::Lookup(e.name);
            if(!e.name.starts_with("GakuSRM.Copy_")||e.label.empty())e.label=m && !m->second.empty()?m->second:ModelLabel(e.name);
            auto cls=objectClassOf ? objectClassOf(r):nullptr;
            e.type=cls && classNameOf ? classNameOf(cls):"Renderer";
        })) return false;
        std::erase_if(entities,[&](auto& pair){return pair.second.seenInScan!=pass;});
        std::erase_if(selected,[&](int id){return !entities.contains(id);});
        if(std::any_of(hits.begin(),hits.end(),[&](auto& h){return !entities.contains(h.id);})) ForgetCandidates();
        std::erase_if(alternatives,[&](auto h){return !entities.contains(h.id)||!entities.at(h.id).visible;});
        scanned=GetTickCount64();
        if(scanned-begin>=16) Log("[Pick] slow scan %zu renderers %llu ms",entities.size(),scanned-begin);
        return true;
    }
    Geometry& Shape(View& view,int id,Entity& e,bool forHit=true) {
        auto [it,fresh]=view.geometry.try_emplace(id);
        auto& shape=it->second;
        if(!fresh||!view.canProject||!view.trianglesLeft)return shape;
        auto r=e.root.get();
        if(!r||GetId(r)!=id)return shape;
        auto go=Invoke(r,ownerMethod,nullptr);
        if(!go)return shape;
        auto tr=Invoke(go,g_getTransform,nullptr);
        bool skin=e.type=="SkinnedMeshRenderer";
        auto& mesh=shape.native;
        if(skin){
            shape.reason="skin bake or transform";
            if(!tr||!Value(tr,transformMatrix,mesh.model)||!LoadSkin(r,mesh))return shape;
        } else {
            bool batched=false;
            if(e.type!="MeshRenderer"||!filterType||!componentMethod){shape.reason="component API";return shape;}
            if(staticBatch&&Value(r,staticBatch,batched)&&batched){shape.reason="static batch";return shape;}
            shape.reason="renderer transform";
            if(!Value(r,rendererMatrix,mesh.model)&&(!tr||!Value(tr,transformMatrix,mesh.model)))return shape;
            void* args[]={filterType};
            auto filter=Invoke(go,componentMethod,args);
            if(!filter){shape.reason="missing filter";return shape;}
            if(!meshMethod){shape.reason="missing sharedMesh method";return shape;}
            auto source=Invoke(filter,meshMethod,nullptr);
            if(!source){shape.reason="sharedMesh null";return shape;}
            if(!LoadTriangles(source,mesh)){
                bool canRead=true;
                bool known=readable&&Value(source,readable,canRead);
                shape.reason=known&&!canRead?"isReadable false":(!vertices||!triangles?"mesh accessors missing":"mesh arrays empty");
                if(!Readback::Load(source,mesh,view.explicitPick,view.transferLeft,view.attempts,shape.reason))return shape;
                view.gpuLoaded=true;
            }
        }
        if(view.trianglesLeft<mesh.indices.size()/3){view.trianglesLeft=0;shape.reason="triangle budget";return shape;}
        view.trianglesLeft-=mesh.indices.size()/3;
        shape.valid=true;
        if(forHit)Silhouette::Project(mesh,view.vp,view.rect,[&](const Silhouette::Face& face){shape.faces.push_back(face);});
        return shape;
    }
    // Re-resolve the renderer every time. Only native indices are reused.
    bool RefreshPose(int id,Silhouette::Mesh& mesh,int mask,std::optional<Root>* cache=nullptr){
        auto it=entities.find(id);
        if(it==entities.end()||it->second.hidden)return false;
        auto& e=it->second;
        auto r=e.root.get();
        if(!r||GetId(r)!=id)return false;
        Update(e,r,mask);
        if(!e.visible)return false;
        auto go=Invoke(r,ownerMethod,nullptr);
        auto tr=go?Invoke(go,g_getTransform,nullptr):nullptr;
        return tr&&Value(tr,transformMatrix,mesh.model)&&LoadSkin(r,mesh,true,cache);
    }
    // Both hover and click sample the exact same projected mesh at the client
    // pixel centre. A bounding box can only exclude candidates, never win.
    std::vector<Hit> Trace(View& view,POINT pt,bool pixelOnly=false) {
        Ray ray{};
        std::vector<Hit> result;
        view.uncertain=false;view.unknown.clear();
        if(!view.canProject||!view.Cast(pt,ray))return result;
        float nearestUnknown=1e30f,skinDepth=2;
        for(int pass=0;pass<2;++pass)for(auto& [id,e]:entities) {
            if(!Matches(e))continue;
            bool skin=e.type=="SkinnedMeshRenderer";
            if(skin!=(pass==0))continue;
            if(e.type!="MeshRenderer"&&e.type!="SkinnedMeshRenderer")continue;
            float t;
            if(!skin||!findById||!view.explicitPick){
                if(!e.visible||!Box(ray,e.bounds,t))continue;
            }
            if(findById){
                Update(e,e.root.get(),view.mask);
                if(!e.visible||!Box(ray,e.bounds,t))continue;
            }
            bool explicitClick=view.explicitPick;
            if(!skin&&explicitClick&&skinDepth<=1){
                auto p=ray.origin,d=ray.direction;
                auto q=view.vp.mul({p.x+t*d.x,p.y+t*d.y,p.z+t*d.z,1});
                if(q.w>0&&q.z/q.w>skinDepth+1e-5f)view.explicitPick=false;
            }
            auto& shape=Shape(view,id,e,!pixelOnly);
            view.explicitPick=explicitClick;
            if(!shape.valid){
                // Unknown bounds are labelled separately, never automatic point targets.
                Vec3 p{ray.origin.x+t*ray.direction.x,ray.origin.y+t*ray.direction.y,ray.origin.z+t*ray.direction.z};
                auto q=view.vp.mul({p.x,p.y,p.z,1});
                float depth=q.w>0?q.z/q.w:-1.f;
                if(std::isfinite(depth)){
                    nearestUnknown=std::min(nearestUnknown,depth);
                    view.unknown.push_back({id,t});
                }
                continue;
            }
            float best=pixelOnly?Silhouette::PixelDepth(shape.native,view.vp,view.rect,pt.x+.5f,pt.y+.5f):2.f;
            if(!pixelOnly)for(auto& face:shape.faces){
                float z;
                if(Silhouette::Contains(face,pt.x+.5f,pt.y+.5f,z))best=std::min(best,z);
            }
            if(skin)skinDepth=std::min(skinDepth,best);
            if(best<=1)result.push_back({id,best});
        }
        std::stable_sort(result.begin(),result.end(),[](auto& a,auto& b){return a.t<b.t;});
        if(nearestUnknown<1e30f&&(result.empty()||nearestUnknown<=result.front().t)){
            view.uncertain=true;
        }
        std::stable_sort(view.unknown.begin(),view.unknown.end(),[](auto a,auto b){
            if((a.t==0)!=(b.t==0))return a.t!=0;
            return a.t<b.t;
        });
        return result;
    }
    void Choose(bool add) {
        if(!add) selected.clear();
        if(hits.empty()){Report("未命中可见渲染器");return;}
        auto h=hits[index];
        if(add && selected.contains(h.id)) selected.erase(h.id);
        else selected.insert(h.id);
        Report(std::to_string(index+1)+"/"+std::to_string(hits.size())+
            " 网格 "+entities.at(h.id).name+" #"+std::to_string(h.id));
    }
    bool Change(Entity& e,bool show,int mask,bool scenery) {
        void* r=e.root.get();
        if(!r || !setter || (!show&&e.locked) || (show && !e.hidden) || (!show && !scenery && e.blocked && !g_ignoreProtection.load())) return false;
        bool before=false,after=false;
        if(!Value(r,enabledMethod,before) || before==show) return false;
        void* args[]={&show};
        Invoke(r,setter,args);
        if(!Value(r,enabledMethod,after) || after!=show) return false;
        Log("[Pick] %s renderer=%d",show?"show":"hide",GetId(r));
        e.hidden=!show;
        e.autoHidden=false;
        Update(e,r,mask);
        return true;
    }

    // Traverse live Transform identities only on explicit user request.
    void Expand(int levels){
        if(selected.size()!=1){Report("请先单选一个部件");return;}
        auto transform=[](Entity& e)->void*{
            auto obj=e.root.get();
            auto go=obj?Invoke(obj,ownerMethod,nullptr):nullptr;
            return go?Invoke(go,g_getTransform,nullptr):nullptr;
        };
        auto ancestor=transform(entities.at(*selected.begin()));
        for(int i=0;ancestor&&i<levels;i++)ancestor=Invoke(ancestor,g_parent,nullptr);
        if(!ancestor||!Invoke(ancestor,g_parent,nullptr)){Report("已到场景根节点，保留原选择");return;}
        auto id=GetId(ancestor);
        if(!id)return;
        for(auto& [key,e]:entities){
            if(e.locked||!e.visible)continue;
            auto t=transform(e);
            for(int i=0;t&&i<32;++i){
                if(GetId(t)==id){selected.insert(key);break;}
                t=Invoke(t,g_parent,nullptr);
            }
        }
        ForgetCandidates();
        Report(GetName(ancestor)+" · 共 "+std::to_string(selected.size())+" 项，请核对后再隐藏");
    }
    // Length-prefix each component, then hex encode for the simple string bridge.
    std::string PathKey(Entity& e,std::unordered_map<int,std::string>& paths){
        if(!g_parent||!g_getTransform)return {};
        auto obj=e.root.get();
        auto go=obj?Invoke(obj,ownerMethod,nullptr):nullptr;
        auto t=go?Invoke(go,g_getTransform,nullptr):nullptr;
        std::string key=e.type+"|";
        for(int i=0;t&&i<64;i++){
            auto id=GetId(t);
            if(!id)return {};
            auto [it,fresh]=paths.try_emplace(id);
            if(fresh){
                auto name=GetName(t);
                if(name.empty())return {};
                it->second=std::to_string(name.size())+":"+name;
            }
            if(it->second.empty())return {};
            key+=it->second;
            t=Invoke(t,g_parent,nullptr);
            if(!t){
                std::string encoded;
                constexpr char hex[]="0123456789abcdef";
                for(unsigned char c:key){encoded+=hex[c>>4];encoded+=hex[c&15];}
                return encoded;
            }
        }
        return {};
    }
    void Preset(bool save,int token,const std::string& data){
        std::unordered_map<int,std::string> names;
        std::map<std::string,int> unique;
        std::set<std::string> wanted;
        size_t total=0;
        if(save){
            savedPaths.clear();saveToken=token;
            for(auto& [id,e]:entities)if(e.hidden){
                ++total;
                auto key=PathKey(e,names);
                if(!key.empty())wanted.insert(key);
            }
        }else{
            selected.clear();ForgetCandidates();
            if(data.size()>60000)return;
            for(size_t i=0,j;i<data.size();i=j+1){
                j=data.find(',',i);
                if(j==std::string::npos)break;
                wanted.insert(data.substr(i,j-i));
            }
            total=wanted.size();
        }
        if(!wanted.empty())for(auto& [id,e]:entities){
            auto key=PathKey(e,names);
            if(wanted.contains(key)&&!unique.emplace(key,id).second)unique[key]=0;
        }
        size_t n=0;
        for(auto& [key,id]:unique)if(id){
            auto& e=entities.at(id);
            if(save&&e.hidden){
                if(savedPaths.size()+key.size()+1>60000)continue;
                savedPaths+=key+",";++n;
            }else if(!save&&!e.locked&&!e.hidden&&e.active&&e.enabled){
                selected.insert(id);++n;
            }
        }
        Report(std::string(save?"可保存 ":"预设选中 ")+std::to_string(n)+"/"+std::to_string(total)+
            (save?" 项，跳过重复路径或超限项":" 项，核对后点击隐藏"));
    }
    // Resolve only on explicit expansion. Names identify a boundary, never a group ID.
    int GroupKey(Entity& e,bool sameMesh){
        auto r=e.root.get();
        if(!r)return 0;
        bool skin=e.type=="SkinnedMeshRenderer";
        if(!skin&&e.type!="MeshRenderer")return 0;
        auto go=Invoke(r,ownerMethod,nullptr);
        if(!go)return 0;
        if(sameMesh){
            if(skin)return skinMesh?GetId(Invoke(r,skinMesh,nullptr)):0;
            if(!filterType||!componentMethod||!meshMethod)return 0;
            void* args[]={filterType};
            auto filter=Invoke(go,componentMethod,args);
            return filter?GetId(Invoke(filter,meshMethod,nullptr)):0;
        }
        auto tr=Invoke(go,g_getTransform,nullptr);
        for(int i=0;tr&&i<24;++i){
            auto name=GetName(tr);
            if(name.starts_with("mdl_chr_")||name.starts_with("mdl_prp_")||name.starts_with("mdl_env_"))
                return GetId(tr);
            tr=Invoke(tr,g_parent,nullptr);
        }
        return skin&&rootBone?GetId(Invoke(r,rootBone,nullptr)):0;
    }
    void Group(bool sameMesh){
        if(selected.size()!=1){Report("请先单选一个部件");return;}
        int key=GroupKey(entities.at(*selected.begin()),sameMesh);
        if(!key){Report("未识别出可靠分组，保留单选，可手动扩选父节点");return;}
        for(auto& [id,e]:entities)
            if(!e.locked&&e.visible&&GroupKey(e,sameMesh)==key)selected.insert(id);
        ForgetCandidates();
        Report(std::string(sameMesh?"共用网格":"同一模型或骨架")+" · 已选 "+std::to_string(selected.size())+" 项，请核对列表");
    }
    void Command(std::string cmd,int target,int mask) {
        if(cmd=="group"||cmd=="sameMesh"){Group(cmd=="sameMesh");return;}
        if(cmd=="selectFiltered"){
            if(!pickFilter){Report("请先选定拾取类型");return;}
            selected.clear();ForgetCandidates();
            for(auto& [id,e]:entities)if(e.visible&&Matches(e))selected.insert(id);
            Report("已选当前类型 "+std::to_string(selected.size())+" 项，核对后可仅显示选中");return;
        }
        if(cmd=="savePaths"){Preset(true,target,{});return;}
        if(cmd.starts_with("loadPaths:")){Preset(false,0,cmd.substr(10));return;}
        if(cmd=="undo"||cmd=="redo"){Replay(cmd=="undo",mask);return;}
        if(cmd=="expand"){Expand(std::clamp(target,1,8));return;}
        if(cmd=="lock"){
            for(int id:selected)entities.at(id).locked=true;
            selected.clear();hover=0;ForgetCandidates();Report("已锁定选择，跳过拾取和隐藏");return;
        }
        if(cmd=="unlock"){if(entities.contains(target))entities.at(target).locked=false;return;}
        if(cmd=="unlockAll"){for(auto& [id,e]:entities)e.locked=false;return;}
        if(cmd=="on" || cmd=="off"){mode=cmd=="on";if(!mode)Readback::Clear();drag=false;hover=0;return;}
        if(cmd=="clear"){selected.clear();ForgetCandidates();Report("已清空选择与候选");return;}
        if(cmd=="candidate"){
            if(!entities.contains(target)||!entities.at(target).visible||
               std::none_of(alternatives.begin(),alternatives.end(),[&](auto h){return h.id==target;})){
                Report("候选已失效，请重新点选");return;
            }
            selected={target};
            Report("手动选中包围盒候选 "+entities.at(target).name+" #"+std::to_string(target)+"，未验证网格");
            return;
        }
        if(cmd=="remove"){selected.erase(target);return;}
        if(cmd=="next"){
            if(hits.empty()){Report("请重新点选");return;}
            index=(index+1)%hits.size();Choose(false);return;
        }
        if(cmd=="invert"){
            for(auto& [id,e]:entities) if(Matches(e) && e.visible && !selected.erase(id)) selected.insert(id);
            ForgetCandidates();return;
        }
        if(cmd=="toggle"&&selected.empty()){Report("当前没有已确认的选择");return;}
        if(cmd=="toggle") cmd=std::any_of(selected.begin(),selected.end(),[](int id){return !entities.at(id).hidden;})?"hide":"show";
        if(cmd=="solo" && std::none_of(selected.begin(),selected.end(),[](int id){
            auto& e=entities.at(id);return e.visible || (e.hidden && e.active);
        })){Report("请先选中可见实体");return;}
        Batch batch;size_t count=0,skipped=0;
        for(auto& [id,e]:entities) {
            bool sel=selected.contains(id);
            bool show=e.hidden && (cmd=="restore" || (cmd=="one" && id==target) || (sel && (cmd=="show" || cmd=="solo")));
            bool hide=!e.hidden && ((cmd=="hide" && sel && e.enabled) || (cmd=="solo" && !sel && e.visible));
            if(!show && !hide) continue;
            if(Change(e,show,mask)){++count;batch.push_back({id,e.generation,e.hidden});} else ++skipped;
        }
        Remember(std::move(batch));
        Report("已更改 "+std::to_string(count)+" 项，受保护或失败 "+std::to_string(skipped)+" 项");
    }
    bool DeleteAllowed(bool focused,bool editing,bool modified,bool busy,bool hasSelection) {
        return focused && !editing && !modified && !busy && hasSelection;
    }
    HWND GameWindow() {
        HWND w=GetForegroundWindow();
        DWORD pid=0;
        wchar_t cls[128]{};
        return w && GetWindowThreadProcessId(w,&pid) && pid==GetCurrentProcessId() &&
            GetClassNameW(w,cls,128) && !wcscmp(cls,L"UnityWndClass")?w:nullptr;
    }
    std::atomic<uint64_t> textInputUntil{};
#include "PickerKeys.inl"
#include "UnityOutline.inl"
#include "PhotoStudio.inl"
#include "WorldOutline.inl"
#include "Surface.inl"
#include "Picture.inl"
#include "Copies.inl"
#include "Arrange.inl"
#include "Layout.inl"
#include "Actors.inl"
#include "ActorInk.inl"
#include "SceneProject.inl"
// Let the game's own LateUpdate see the scaled actor before it aligns the
// dependent meshes. Use the loader's shared observer only, never a second hook.
namespace ActorSync {
    GakuActorEntryService service{};
    bool registered=false,attempted=false;
    void Before(void*,void* actor){
        if(!registered||!actor||!g_api.ready||!Actors::Holding()||
           GetCurrentThreadId()!=unityThread.load())return;
        FrameObjects frame;
        auto go=Invoke(actor,ownerMethod,nullptr);
        auto t=go?Invoke(go,g_getTransform,nullptr):nullptr;
        if(t)Actors::Maintain(t);
    }
    void Start(){
        if(attempted||!Actors::Holding()||!g_host||!g_host->queryService||!ownerMethod||!g_getTransform)return;
        attempted=true;
        static const GakuActorEntryBinding binding{GAKU_SERVICE_VERSION,sizeof(GakuActorEntryBinding),
            GAKU_ACTOR_ENTRY_BEFORE,"gakusrm.actor-scale",Before,nullptr};
        if(g_host->queryService(g_host->hostContext,GAKU_SERVICE_ACTOR_ENTRY,GAKU_SERVICE_VERSION,
               sizeof(service),&service)==GAKU_OK&&service.registerEntry&&service.unregisterEntry)
            registered=service.registerEntry(service.context,&binding)==GAKU_OK;
        Log("[Pick] actor scale before LateUpdate=%d (tick and render fallback)",int(registered));
    }
    void Stop(){
        if(registered){registered=false;service.unregisterEntry(service.context,GAKU_ACTOR_ENTRY_BEFORE);}
        attempted=false;
    }
}

#include "Handles.inl"
#include "Monitor.inl"
    void BindStudio(){
        auto method=[](void* c,const char* n,int argc=0){return c?g_api.methodFromName(c,n,argc):nullptr;};
        Surface::Bind();Ink::Bind();Picture::Bind();
        replayTransform=Studio::ReplayTransform;
        auto renderer=g_api.classFromName(coreModule,"UnityEngine","Renderer");
        Copies::materials=method(renderer,"get_sharedMaterials");
        if(!Copies::materials)Copies::materials=method(renderer,"GetSharedMaterialArray");
        Copies::setMaterials=method(renderer,"set_sharedMaterials",1);
        if(!Copies::setMaterials)Copies::setMaterials=method(renderer,"set_materials",1);
        Copies::shared=method(renderer,"get_sharedMaterial");
        Copies::subMeshes=method(meshClass,"get_subMeshCount");
        Log("[Pick] copy batch=%p materials=%p setter=%p shared=%p subMeshes=%p",
            staticBatch,Copies::materials,Copies::setMaterials,Copies::shared,Copies::subMeshes);
        Arrange::inverse=method(g_transformClass,"get_worldToLocalMatrix");
        auto& a=Studio::api;
        a.flags=method(g_cameraClass,"get_clearFlags");
        a.setFlags=method(g_cameraClass,"set_clearFlags",1);
        a.color=method(g_cameraClass,"get_backgroundColor");
        a.setColor=method(g_cameraClass,"set_backgroundColor",1);
        a.child=method(g_transformClass,"GetChild",1);
        const char* fields[]={"localPosition","localEulerAngles","localScale"};
        for(int i=0;i<3;++i){
            a.read[i]=method(g_transformClass,(std::string("get_")+fields[i]).c_str());
            a.write[i]=method(g_transformClass,(std::string("set_")+fields[i]).c_str(),1);
        }
    }


#include "PickerOverlay.inl"
#include "InstanceCapture.inl"
#include "PixelPick.inl"
    RECT DragRect() {
        return {std::min(start.x,cursor.x),std::min(start.y,cursor.y),
                std::max(start.x,cursor.x)+1,std::max(start.y,cursor.y)+1};
    }
    void Run() {
        struct PresentOnExit { ~PresentOnExit(){Overlay::Pump();} } pump;
        Studio::Poll();Actors::Poll();Ink::Poll();ActorSync::Start();Surface::Poll();Picture::Poll();
        auto now=GetTickCount64();
        ModelMonitor::UpdateSnapshot(now);
        std::vector<std::pair<std::string,int>> work;
        {std::lock_guard lock(bridge);work.swap(queue);}
        auto down=[](int k){return !!(GetAsyncKeyState(k)&0x8000);};
        HWND win=GameWindow();
        try {Seg::Poll(win);}catch(...){Seg::Cancel("分割中止，无法分配资源");}
        bool ctrl=down(VK_CONTROL),add=down(VK_SHIFT);
        static unsigned last{};
        int mods=int(ctrl)|int(add)*2|int(down(VK_MENU))*4;
        // Modifier release must not trigger another action on the same held key.
        static bool held[256]{};
        bool fresh[256]{};
        for(int binding:PickerKeys::bindingsVK){
            int vk=binding&255;if(!vk)continue;
            bool active=down(vk);
            fresh[vk]|=active&&!held[vk];held[vk]=active;
        }
        unsigned keys=down(VK_RBUTTON)|PickerKeys::Read([&](int vk){return fresh[vk];},mods)|(down(VK_DELETE)<<4);
        unsigned pressed=keys&~last;last=keys;
        if(win&&(pressed&~17u)&&!drag&&!(keys&1)&&now>=textInputUntil.load()&&!down(VK_LWIN)&&!down(VK_RWIN)){
            GUITHREADINFO gui{sizeof(GUITHREADINFO)};
            if(GetGUIThreadInfo(0,&gui)&&gui.hwndFocus==win){
                if((pressed&2048)&&selected.size()==1)work.emplace_back("duplicate",*selected.begin());
                else if(pressed&1024)work.emplace_back("mute",0);
                else if((mode||!selected.empty()||!undo.empty()||!redo.empty())&&(pressed&768))
                    work.emplace_back((pressed&512)?"redo":"undo",0);
                else if(pressed&128)work.emplace_back(gameLine?"windowLine":"gameLine",0);
                else if(pressed&64)work.emplace_back("viewport",0);
                else if(pressed&32)work.emplace_back("segment",0);
                else if(pressed&8)work.emplace_back("restore",0);
                else if(pressed&4)work.emplace_back("toggle",0);
                else if(pressed&2)work.emplace_back("next",0);
            }
        }
        PixelPick::Poll(!win||!work.empty()||drag||(pressed&17));
        std::erase_if(work,[](auto& item){
            auto& cmd=item.first;
            if(cmd=="saved"){savedPaths.clear();saveToken=0;Publish();return true;}
            if(cmd=="monitor"){ModelMonitor::Set(item.second!=0);return true;}
            if(cmd.starts_with("multi:")){Arrange::Begin(cmd,item.second);return true;}
            if(cmd.starts_with("delta:")){Arrange::Delta(cmd,item.second);return true;}
            if(cmd=="multiEnd"){
                if(item.second==Arrange::multi.token)Arrange::Finish();
                Publish();return true;
            }
            if(Arrange::multi.token)Arrange::Finish();
            if(cmd.starts_with("keys:")){
                bool ok=PickerKeys::Configure(cmd.substr(5));
                if(!ok||item.second){Report(ok?"快捷键已更新":"快捷键冲突或保留键");Publish();}
                return true;
            }
            if(cmd=="world"){worldSpace=item.second!=0;Publish();return true;}
            if(cmd.size()==5&&cmd.starts_with("step")&&cmd[4]>='0'&&cmd[4]<='2'){
                int k=cmd[4]-'0';
                steps[k]=std::clamp(item.second,0,k==1?180000:10000)*.001f;
                Publish();return true;
            }
            if(cmd=="treeClose"){treeJson="[]";Arrange::branches.clear();Publish();return true;}
            if(cmd.starts_with("ink:")||cmd=="inkReset"){
                Ink::Command(item.second,cmd);Publish();return true;
            }
            if(cmd=="actorHold"||cmd=="actorRelative"){
                Actors::Configure(cmd=="actorHold"?item.second!=0:actorHold,cmd=="actorRelative"?item.second!=0:actorRelative);
                Publish();return true;
            }
            if(cmd=="handles"){
                handleMode=std::clamp(item.second,0,3);
                if(!handleMode)Handles::Stop();
                Report(handleMode?"右键拖动道具坐标轴，Shift 微调，Esc 取消":"三轴手柄已关闭");
                Publish();return true;
            }
            if(cmd.starts_with("frame:")){
                auto it=entities.find(item.second);
                if(it==entities.end()||selected.size()!=1||!selected.contains(item.second)||
                   it->second.hidden||it->second.locked)return true;
                auto prefix="frame:"+std::to_string(it->second.generation)+":";
                if(!cmd.starts_with(prefix+"prop")||cmd.size()<=prefix.size()+7||cmd[prefix.size()+6]!='=')return true;
                cmd.erase(0,prefix.size());
            }
            if(cmd=="propBegin"||cmd=="propEnd"){gesture=cmd=="propBegin"?++sequence:0;return true;}
            if((cmd.starts_with("prop")&&cmd.size()>7&&cmd[6]=='=')||cmd=="resetBackdrop"||cmd=="resetProps"||
               (cmd.size()==7&&cmd.starts_with("prop")&&(cmd.back()=='+'||cmd.back()=='-'))){
                if(cmd=="resetBackdrop"){Picture::active.reset();Report(Studio::RestoreBackground()?"已结束纯色背景":"还原背景失败，请重试");}
                else if(cmd=="resetProps")Studio::ResetProps(item.second);
                else Studio::Adjust(cmd,item.second);
                Studio::SyncValues();
                Publish();return true;
            }
            if(item.first=="gpuPick"||item.first=="filter"){
                if(item.first=="filter")pickFilter=std::clamp(item.second,0,2);
                else gpuPick=item.second!=0;
                ForgetCandidates();hover=0;drag=false;painted=0;
                Report("拾取设置已更新，已有选择保持不变");Publish();return true;
            }
            if(item.first=="mute"){
                muted=!muted;painted=0;
                if(muted){Overlay::Hide();WorldLine::Release();}
                Publish();return true;
            }
            if(item.first=="opacity"||item.first=="width"||item.first=="pickRGB"||item.first=="hoverRGB"){
                if(item.first=="opacity")opacity=std::clamp(item.second,10,100);
                else if(item.first=="width")lineWidth=std::clamp(item.second,10,80);
                else (item.first=="pickRGB"?pickRGB:hoverRGB)=item.second&0xffffff;
                painted=0;Overlay::dirty=true;return true;
            }
            bool enable=item.first=="gameLine"||item.first=="worldLine";
            if(!enable&&item.first!="windowLine")return false;
            if(gameLine==enable&&!GameLine::blocked)return true;
            Overlay::Hide();
            WorldLine::Release();
            if(enable)Overlay::DestroySurface();
            painted=0;
            gameLine=enable;
            GameLine::blocked=false;
            lineInfo=enable?"实体描边 · 等待点选":"外部浮层";
            Report(enable?"已选用实体描边":"已选用外部浮层");
            Publish();
            return true;
        });
        if(std::erase_if(work,[](auto& item){return item.first=="viewport";})){
            liveMode=(liveMode+1)%3;
            Report(liveMode==1?"Live 宽银幕 40:17":liveMode==2?"原始窗口映射":"自动识别 Live 视口");
            ForgetCandidates();drag=false;hover=0;painted=0;Overlay::Hide();Publish();
        }
        if(std::erase_if(work,[](auto& item){return item.first=="segment";})){
            try {Seg::Request();Publish();}catch(...){Seg::Cancel("分割初始化失败");}
        }
        if(win && (pressed&16)) {
            GUITHREADINFO info{sizeof(GUITHREADINFO)};
            bool focused=GetGUIThreadInfo(0,&info) && info.hwndFocus==win;
            if(DeleteAllowed(focused,now<textInputUntil.load(),ctrl||add||down(VK_MENU)||
                down(VK_LWIN)||down(VK_RWIN),drag||(keys&1)||!work.empty(),!selected.empty()))
                work.emplace_back("hide",0);
        }
        RECT rc{};
        static int pressedHover=0;
        static POINT hoverPt{};
        bool inside=win && GetCursorPos(&cursor) && !ModelMonitor::Covers(cursor) && ScreenToClient(win,&cursor) &&
            GetClientRect(win,&rc) && PtInRect(&rc,cursor);
        bool track=inside||(gameLine&&win&&!selected.empty());
        if(!inside || down(VK_MENU)){drag=false;hover=0;pressedHover=0;if(!track)Overlay::Hide();}
        bool click=false,box=false;
        bool handled=Handles::Tick(win,inside&&!muted&&!drag&&!down(VK_MENU)&&now>=textInputUntil.load(),
                                   cursor,pressed&1,keys&1,add,down(VK_ESCAPE));
        if(handled){hover=0;pressedHover=0;}
        if(!handled && inside && !down(VK_MENU) && (pressed&1)) {
            if(mode){
                start=cursor;drag=true;
                pressedHover=(now-painted<300 && abs(hoverPt.x-cursor.x)+abs(hoverPt.y-cursor.y)<=3)?hover:0;
            }
            else click=ctrl;
        }
        if(drag && !(keys&1)) {
            drag=false;
            box=abs(start.x-cursor.x)+abs(start.y-cursor.y)>6;
            click=!box;
        }
        bool action=click || box || !work.empty();
        bool refresh=(mode || backgroundOn || !selected.empty() || !entities.empty()) && now-scanned>=1500;
        // A moving background under the cursor used to force a second full-depth mask.
        bool follow=selected.size()==1&&entities.contains(*selected.begin())&&
            entities.at(*selected.begin()).type=="SkinnedMeshRenderer"&&findById;
        bool preview=!handled&&!muted&&inside&&mode&&(!follow||add);
        bool draw=!muted&&track && (mode || !selected.empty()) && now-painted>=(findById?(follow&&!preview&&!drag?300u:50u):220u);
        if(!muted&&follow&&!preview&&hover)draw=true;
        if(draw&&!findById)refresh=true;
        if(!action && !refresh && !draw) return;
        View view;
        static bool firstAction=true;
        if(firstAction) Log("[Pick] first action begin");
        bool open=view.Open(win);
        std::vector<Hit> sampled;
        if(action || refresh) {
            auto traceStart=std::chrono::steady_clock::now();
            bool reuse=click&&work.empty()&&!refresh&&findById&&mode&&!entities.empty()&&now-scanned<500;
            // No scene enumeration on passive tracking outside picker mode.
            if(!action && !mode && !backgroundOn && alternatives.empty() && findById) {
                std::erase_if(entities,[&](auto& pair){
                    auto& e=pair.second;
                    if(!e.hidden && !e.locked && !selected.contains(pair.first)) return false;
                    auto r=e.root.get();
                    if(!r){selected.erase(pair.first);ForgetCandidates();return true;}
                    Update(e,r,view.mask);
                    return false;
                });
                scanned=now;
            } else if(!reuse&&!Scan(view.mask)){
                scanned=now;
                ForgetCandidates();selected.clear();hover=0;
                Report("无法枚举 Renderer");Publish();Overlay::Hide();return;
            }
            if(!Copies::owned.empty())Copies::Prune();
            if(refresh&&backgroundOn)Studio::RefreshBackground(view.mask);
            if(firstAction){Log("[Pick] scan returned %zu renderers",entities.size());firstAction=false;}
            for(auto& [cmd,target]:work){
                if(cmd.starts_with("tint:")||cmd=="surfaceReset"||cmd=="surfaceAll"){Surface::Command(cmd,target);continue;}
                if(cmd=="picture"){Picture::Show(target);continue;}
                if(cmd.starts_with("actorAt:")){
                    int key=0;auto end=cmd.data()+cmd.size();auto r=std::from_chars(cmd.data()+8,end,key);
                    if(r.ec==std::errc{}&&r.ptr==end&&key){Actors::Arm(target,key);Project::Parts();}
                    continue;
                }
                if(cmd=="actorArm"){Actors::Arm(target);Project::Parts();continue;}
                if(cmd=="actorOff"){Actors::Disarm();Handles::Stop();Report("已退出编辑，保持中的角色 "+std::to_string(heldActors)+" 个");continue;}
                if(cmd=="actorReset"||cmd=="actorAll"){
                    bool all=cmd=="actorAll";
                    if((all||Actors::Current())&&!Ink::Clear(all?0:Actors::rootId)){
                        Report("角色材质尚未还原，请重试");continue;
                    }
                    Actors::Reset(all);continue;
                }
                if(cmd.starts_with("pose:")){Actors::Move(cmd,target);continue;}
                if(cmd=="duplicate"){Copies::Duplicate(target,view.mask);continue;}
                if(cmd=="dropCopy"){Copies::Remove(target);continue;}
                if(cmd=="tree"){Arrange::Tree();continue;}
                if(cmd=="branch"){Arrange::Select(target);continue;}
                if(cmd.starts_with("nudge")){Arrange::Nudge(cmd);continue;}
                if(cmd=="parts"){Project::Parts();continue;}
                if(cmd=="partHide"||cmd=="partShow"){Project::Toggle(target,cmd=="partShow",view.mask);continue;}
                if(cmd.starts_with("place:")){Project::Place(cmd);continue;}
                if(cmd=="saveProject"||cmd=="saveActor"){Project::Save(target,cmd=="saveActor");continue;}
                if(cmd.starts_with("project:")){Project::Load(cmd.substr(8),view.mask);Project::Parts();continue;}
                if(cmd.starts_with("preset:")){
                    Project::Preset p;
                    bool ok=actorTarget==target&&Project::Parse(cmd.substr(7),p)&&Project::Apply(p);
                    Report(ok?"已应用角色预设":"未完全应用，请检查绑定、描边支持及缩放范围");continue;
                }
                if(cmd=="saveLayout"){Studio::SaveLayout(target);continue;}
                if(cmd.starts_with("layout:")){
                    Studio::LoadLayout(cmd.substr(7),view.mask);
                    if(Picture::active&&Studio::background&&!Studio::Same(Studio::background->applied,{0,0,0,1}))Picture::active.reset();
                    continue;
                }
                if(cmd=="backdrop"){if(Studio::Photo("photoKeep",view.mask,target))Picture::active.reset();continue;}
                if(cmd=="restore"&&backgroundOn)Studio::RestoreBackground();
                if(cmd=="photoModel"&&!selected.contains(target)){Report("选择已改变，取消清场");continue;}
                if(cmd=="photoModel"||cmd=="photoHide"||cmd=="photoKeep")Studio::Photo(cmd,view.mask);
                else Command(cmd,target,view.mask);
            }
            if((click || box) && (!open||!view.canProject)){
                selected.clear();ForgetCandidates();Report("主相机或投影接口不可用，已取消选择");
            }
            else if(click) {
                auto afterScan=std::chrono::steady_clock::now();
                view.explicitPick=true;
                sampled=Trace(view,mode?start:cursor,true);
                view.explicitPick=false;
                hits=sampled;index=0;alternatives=view.unknown;
                if(view.uncertain&&hits.empty()){
                    selected.clear();
                    Report("仅有 "+std::to_string(alternatives.size())+" 个包围盒候选，请在面板核对后手动选择");
                }
                else if(mode&&!view.gpuLoaded&&pressedHover&&(hits.empty()||hits.front().id!=pressedHover)){
                    selected.clear();ForgetCandidates();Report("鼠标按下后目标变化，已取消选择");
                } else {
                    if(!PixelPick::Start(view,mode?start:cursor,add))Choose(add);
                    if(view.uncertain&&!hits.empty()&&selected.contains(hits.front().id))Report("网格命中 "+entities.at(hits.front().id).name+" #"+
                        std::to_string(hits.front().id)+"，存在不可读候选，请核对选中轮廓");
                }
                auto endTrace=std::chrono::steady_clock::now();
                Log("[Pick] click scan=%.2f ms trace=%.2f ms reuse=%d reads=%d",
                    std::chrono::duration<double,std::milli>(afterScan-traceStart).count(),
                    std::chrono::duration<double,std::milli>(endTrace-afterScan).count(),int(reuse),8-view.attempts);
                for(size_t i=0;i<std::min<size_t>(alternatives.size(),3);++i){
                    int id=alternatives[i].id;
                    Log("[Pick] bounds id=%d name=%s reason=%s",id,entities.at(id).name.c_str(),view.geometry.at(id).reason);
                }
                Log("[Pick] boundsOnly=%zu mapped=%.0f,%.0f %.0fx%.0f pixels=%.0fx%.0f",alternatives.size(),
                    view.rect.left,view.rect.top,view.rect.width,view.rect.height,view.viewport.w,view.viewport.h);
                Log("[Pick] pixel=(%ld,%ld) client=%ldx%ld screen=%dx%d camera=%d hit=%d candidates=%zu",
                    cursor.x,cursor.y,view.client.right,view.client.bottom,view.w,view.h,GetId(view.camera),
                    hits.empty()?0:hits.front().id,hits.size());
            }
            else if(box) {
                ForgetCandidates();
                if(!add) selected.clear();
                auto rect=DragRect();
                for(auto& [id,e]:entities) {
                    RECT r{};
                    if(Matches(e) && e.visible && view.Project(e.bounds,r) && r.left>=rect.left && r.top>=rect.top &&
                       r.right<=rect.right && r.bottom<=rect.bottom) selected.insert(id);
                }
                Report("框选后共 "+std::to_string(selected.size())+" 项");
            }
            if(action && GetTickCount64()-now>=16)
                Log("[Pick] slow action %llu ms",GetTickCount64()-now);
            Studio::SyncValues();
            Publish();
            if(Actors::poses.empty()&&Arrange::branches.empty()&&Copies::owned.empty()&&undo.empty()&&redo.empty()&&!mode && selected.empty() && alternatives.empty() && std::none_of(entities.begin(),entities.end(),[](auto& p){return p.second.hidden||p.second.locked;})){
                entities.clear();ForgetCandidates();
            }
        }
        if(muted || !track || !open || (!mode && selected.empty())) {Overlay::Hide();return;}
        if(!draw && !action) return;
        painted=now;
        hoverPt=cursor;
        hover=0;
        if(preview && !drag && view.canProject) {
            if(!click)sampled=Trace(view,cursor,true);
            if(!sampled.empty())hover=sampled.front().id;
        }
        if(!drag&&!hover&&selected.empty()){Overlay::Hide();return;}
        Overlay::Snapshot snapshot;
        snapshot.owner=win;snapshot.hoverId=hover;snapshot.dragging=drag;
        if(drag)snapshot.box=DragRect();
        auto outline=[&](int id){
            auto& e=entities.at(id);
            if(e.hidden||e.locked)return;
            if(findById&&!view.geometry.contains(id))Update(e,e.root.get(),view.mask);
            if(!e.visible)return;
            if(gameLine&&snapshot.items.size()>=32)return;
            auto& shape=Shape(view,id,e,false);
            if(shape.valid)snapshot.items.push_back({id,selected.contains(id),std::move(shape.native),bool(findById)&&e.type=="SkinnedMeshRenderer"});
        };
        // Do not let the nearest hover mask cover a deeper Ctrl+J selection.
        bool cycling=index>0&&index<hits.size()&&selected.contains(hits[index].id)
            && !sampled.empty()&&sampled.front().id==hits.front().id;
        for(int id:selected){
            if(gameLine&&snapshot.items.size()>=32)break;
            if(!view.trianglesLeft&&!view.geometry.contains(id))continue;
            outline(id);
        }
        if(hover&&!cycling&&!selected.contains(hover)&&
            (add||selected.size()!=1||entities.at(*selected.begin()).type!="SkinnedMeshRenderer"))outline(hover);
        Overlay::Submit(std::move(snapshot));
    }
    void Stop() {
        ActorSync::Stop();ModelMonitor::Stop();Arrange::Finish();PickerKeys::Stop();
        PixelPick::Stop();
        Picture::active.reset();Surface::Reset(0);Ink::Clear(0);Actors::Reset(true);
        Studio::Stop();
        Seg::preparing=false;
        if(Seg::job.valid())Seg::job.wait();
        Handles::Stop();gesture=0;handleMode=0;
        Overlay::Stop();WorldLine::Release();
        Copies::Prune(true);Arrange::branches.clear();treeJson="[]";
        Readback::Clear();
        if(!findById && !entities.empty()) Scan(-1);
        for(auto& [id,e]:entities) if(e.hidden) Change(e,true,-1);
        entities.clear();undo.clear();redo.clear();selected.clear();ForgetCandidates();
        mode=false;drag=false;hover=0;actorChoices="[]";actorSource=0;
        savedPaths.clear();saveToken=0;propState="null";propCount=0;
        {std::lock_guard lock(bridge);queue.clear();}
        Publish();
    }
}
