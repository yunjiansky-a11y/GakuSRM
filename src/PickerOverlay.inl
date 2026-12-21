#include "OutlineMask.inl"
// Only the external overlay uses screen-space rasterization.
namespace Overlay {
    HWND window{};
    HDC dc{};
    HBITMAP dib{};
    HGDIOBJ original{};
    uint32_t* pixels{};
    int width{},height{};
    Silhouette::Buffer mask;
    std::vector<uint32_t> scratch;
    LRESULT CALLBACK Paint(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
        if(msg==WM_NCHITTEST)return HTTRANSPARENT;
        if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
        return DefWindowProcW(w,msg,wp,lp);
    }
    void HideWindow(){if(IsWindow(window)&&IsWindowVisible(window))ShowWindow(window,SW_HIDE);}
    void Conceal(){HideWindow();}
    void Release(){
        if(original)SelectObject(dc,original);
        if(dib)DeleteObject(dib);
        if(dc)DeleteDC(dc);
        dc=nullptr;dib=nullptr;original=nullptr;pixels=nullptr;
    }
    void DestroySurface(){
        if(IsWindow(window))DestroyWindow(window);
        window=nullptr;
        Release();
        mask={};scratch.clear();
    }
    bool Begin(HWND owner,int w,int h){
        if(!owner||w<=0||h<=0||int64_t(w)*h>16777216)return false;
        if(!IsWindow(window)||GetWindow(window,GW_OWNER)!=owner){
            DestroySurface();
            WNDCLASSW c{};
            c.lpfnWndProc=Paint;
            c.hInstance=GetModuleHandleW(nullptr);
            c.lpszClassName=L"GakuSRM.Silhouette";
            RegisterClassW(&c);
            window=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
                c.lpszClassName,L"",WS_POPUP,0,0,0,0,owner,nullptr,c.hInstance,nullptr);
            if(!window)return false;
        }
        if(!pixels||width!=w||height!=h){
            Release();
            BITMAPINFO info{};
            info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;
            info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
            info.bmiHeader.biCompression=BI_RGB;
            dc=CreateCompatibleDC(nullptr);
            void* data=nullptr;
            dib=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&data,nullptr,0);
            if(!dc||!dib||!data){Release();return false;}
            original=SelectObject(dc,dib);
            pixels=static_cast<uint32_t*>(data);
            width=w;height=h;
        }
        return true;
    }
    // Reuse only copied geometry across ticks. No Unity object pointers survive.
    struct ItemMesh {int id;bool picked;Silhouette::Mesh mesh;bool animated=false;};
    struct Snapshot {
        HWND owner{};
        std::vector<ItemMesh> items;
        bool dragging{};
        RECT box{};
        int hoverId{};
    };
    Snapshot current;
    Silhouette::OutlineMask fast;
    Silhouette::Matrix lastVP{};
    Silhouette::Viewport lastRect{};
    POINT lastOrigin{};
    bool dirty=true;
    void Hide(){current={};dirty=true;Conceal();}
    bool Same(const Snapshot& a,const Snapshot& b){
        if(a.owner!=b.owner||a.dragging!=b.dragging||a.hoverId!=b.hoverId||a.items.size()!=b.items.size()||
           (a.dragging&&!EqualRect(&a.box,&b.box)))return false;
        for(size_t i=0;i<a.items.size();++i){
            auto& x=a.items[i];auto& y=b.items[i];
            if(x.id!=y.id||x.picked!=y.picked||memcmp(&x.mesh.model,&y.mesh.model,sizeof(x.mesh.model))||
                x.mesh.vertices.size()!=y.mesh.vertices.size()||x.mesh.indices!=y.mesh.indices||
                (!x.mesh.vertices.empty()&&memcmp(x.mesh.vertices.data(),y.mesh.vertices.data(),x.mesh.vertices.size()*sizeof(Vec3))))return false;
        }
        return true;
    }
    void Submit(Snapshot next){
        if(!next.dragging&&next.items.empty()){Hide();return;}
        if(!Same(current,next)){current=std::move(next);dirty=true;}
    }
    int submittedW{},submittedH{};
    void Render(const View& view,POINT origin){
        auto& s=current;
        if(!dirty&&!memcmp(&lastVP,&view.vp,sizeof(lastVP))&&!memcmp(&lastRect,&view.rect,sizeof(lastRect))
            &&lastOrigin.x==origin.x&&lastOrigin.y==origin.y)return;
        lastVP=view.vp;lastRect=view.rect;lastOrigin=origin;dirty=false;
        int cw=view.client.right,ch=view.client.bottom;
        int left=cw,top=ch,right=0,bottom=0;
        auto include=[&](float x,float y){
            left=std::min(left,int(std::floor(x)));top=std::min(top,int(std::floor(y)));
            right=std::max(right,int(std::ceil(x)));bottom=std::max(bottom,int(std::ceil(y)));
        };
        if(s.dragging){include(s.box.left,s.box.top);include(s.box.right,s.box.bottom);}
        static std::vector<std::pair<int,Silhouette::Face>> triangles;
        triangles.clear();
        for(auto& item:s.items){
            Silhouette::Project(item.mesh,view.vp,view.rect,[&](Silhouette::Face f){
                include(f.a.x,f.a.y);include(f.b.x,f.b.y);include(f.c.x,f.c.y);
                triangles.emplace_back(item.id,f);
            });
        }
        if(right<=left||bottom<=top){Conceal();return;}
        // Keep padding for edge feathering. Bucket allocations during zoom.
        int w=std::min(cw,((right-left+12+63)/64)*64);
        int h=std::min(ch,((bottom-top+12+63)/64)*64);
        left=std::clamp(left-6,0,cw-w);
        top=std::clamp(top-6,0,ch-h);
        if(w<=0||h<=0||int64_t(w)*h>16777216){Conceal();return;}
        submittedW=w;submittedH=h;
        if(!Begin(s.owner,w,h)){dirty=true;Conceal();return;}
        uint32_t* dst=pixels;
        bool solo=s.items.size()==1;
        if(solo)fast.reset(w,h);
        else if(!mask.resize(w,h)){Conceal();return;}
        for(auto& [id,f]:triangles){
            for(auto p:{&f.a,&f.b,&f.c}){p->x-=left;p->y-=top;}
            if(solo)fast.triangle(f);else mask.draw(f,id);
        }
        bool small=!solo&&(mask.w!=w||mask.h!=h);
        if(small)scratch.resize(mask.ids.size());
        bool shown=solo?fast.paint(dst,s.items[0].picked?pickRGB:hoverRGB):
            mask.paint(small?scratch.data():dst,s.hoverId,selected,pickRGB,hoverRGB);
        if(!shown&&!s.dragging){Conceal();return;}
        if(small)for(int y=0;y<h;++y){
            int row=(y*mask.h/h)*mask.w;
            for(int x=0;x<w;++x)dst[y*w+x]=scratch[row+x*mask.w/w];
        }
        if(s.dragging){
            RECT r=s.box;OffsetRect(&r,-left,-top);
            for(int y=std::max(0,int(r.top));y<std::min(h,int(r.bottom));++y)
                for(int x=std::max(0,int(r.left));x<std::min(w,int(r.right));++x)
                    dst[y*w+x]=Silhouette::Buffer::premul(0x85CFEB,
                        x==r.left||x==r.right-1||y==r.top||y==r.bottom-1?195:22);
        }
        POINT pos{origin.x+left,origin.y+top},src{};
        SIZE size{w,h};
        BLENDFUNCTION blend{AC_SRC_OVER,0,static_cast<unsigned char>(opacity*255/100),AC_SRC_ALPHA};
        if(!UpdateLayeredWindow(window,nullptr,&pos,&size,dc,&src,0,&blend,ULW_ALPHA)){
            dirty=true;Conceal();return;
        }
        if(!IsWindowVisible(window))ShowWindow(window,SW_SHOWNOACTIVATE);
    }
    using Clock=std::chrono::steady_clock;
    GakuRenderFrameService service{};
    bool registered=false,inFrame=false;
    uint64_t ticks=0,lastRender=0;
    void Present(){
        if(gameLine||!current.owner||inFrame||GetCurrentThreadId()!=unityThread.load())return;
        inFrame=true;
        struct Guard{~Guard(){inFrame=false;}} guard;
        auto startTime=Clock::now();
        auto owner=current.owner;
        POINT origin{};
        if(GameWindow()!=owner||!ClientToScreen(owner,&origin)){Hide();return;}
        View v;
        if(!v.Open(owner)||!v.canProject){Conceal();dirty=true;return;}
        // The camera and the skinned vertices must describe the same render frame.
        auto count=current.items.size();
        std::erase_if(current.items,[&](auto& item){
            if(!item.animated)return false;
            dirty=true;
            return !RefreshPose(item.id,item.mesh,v.mask);
        });
        if(count&&!current.dragging&&current.items.empty()){Hide();return;}
        auto poseEnd=Clock::now();
        Render(v,origin);
        auto elapsed=std::chrono::duration<double,std::milli>(Clock::now()-startTime).count();
        static Clock::time_point lastLog{};
        if(elapsed>=5 && startTime-lastLog>std::chrono::seconds(2)){
            Log("[Pick] outline %.2f ms pose+view=%.2f ms area=%dx%d items=%zu backend=%s",elapsed,
                std::chrono::duration<double,std::milli>(poseEnd-startTime).count(),submittedW,submittedH,current.items.size(),"Win32");
            lastLog=startTime;
        }
    }
    void BeforeRender(void*,int normal){
        if(!normal||!registered||!g_api.ready||GetCurrentThreadId()!=unityThread.load())return;
        if(!lastRender)Log("[Pick] render frame active");
        lastRender=ticks;
        Actors::Maintain();
        if(!gameLine)Present();
    }
    void Pump(){
        ++ticks;
        if(gameLine)WorldLine::Sync(current);
        if((gameLine||!current.owner)&&!Actors::Holding())return;
        static bool attempted=false;
        if(!attempted&&g_host&&g_host->queryService){
            attempted=true;
            static const GakuRenderFrameBinding binding{GAKU_SERVICE_VERSION,sizeof(GakuRenderFrameBinding),
                "gakusrm.silhouette",BeforeRender,nullptr,nullptr};
            if(g_host->queryService(g_host->hostContext,GAKU_SERVICE_RENDER_FRAME,GAKU_SERVICE_VERSION,
                sizeof(service),&service)==GAKU_OK&&service.registerObserver&&service.unregisterObserver)
                registered=service.registerObserver(service.context,&binding)==GAKU_OK;
            Log("[Pick] render observer=%d (tick fallback enabled)",int(registered));
        }
        if(!gameLine&&current.owner&&(!registered||!lastRender||ticks-lastRender>1))Present();
    }
    void Stop(){
        if(registered){registered=false;service.unregisterObserver(service.context);}
        Hide();DestroySurface();fast={};
    }
}
