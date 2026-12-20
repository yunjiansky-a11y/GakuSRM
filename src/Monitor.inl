// The monitor thread owns its HWND. Only Tick reads Unity objects.
namespace ModelMonitor {
struct Snapshot {
    std::string title,detail,parent,message,rows[3];
    int count=0;
    bool enabled=false,quiet=false,canUndo=false;
    bool operator==(const Snapshot&)const=default;
};
std::atomic<HWND> window{};
std::atomic<bool> quit{},failed{};
HANDLE worker{};
std::mutex guard;
Snapshot pending;
POINT saved{};
bool moved=false;
int scale=96;
int px(int n){return MulDiv(n,scale,96);}
std::wstring Wide(const std::string& s){
    int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,nullptr,0);
    if(n<=1)return {};
    std::wstring w(n,L' ');
    MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,w.data(),n);
    w.pop_back();return w;
}
RECT Tile(int i){
    int x=12+(i%4)*84;
    return {px(x),px(222),px(x+78),px(254)};
}
void Paint(HWND w){
    PAINTSTRUCT ps{};
    auto screen=BeginPaint(w,&ps);
    RECT box{};GetClientRect(w,&box);
    auto dc=CreateCompatibleDC(screen);
    auto bmp=CreateCompatibleBitmap(screen,box.right,box.bottom);
    if(!dc||!bmp){
        if(dc)DeleteDC(dc);
        if(bmp)DeleteObject(bmp);
        EndPaint(w,&ps);return;
    }
    auto old=SelectObject(dc,bmp);
    Snapshot s;
    {std::lock_guard lock(guard);s=pending;}
    auto fill=[&](RECT r,COLORREF c){
        SetDCBrushColor(dc,c);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    };
    fill(box,RGB(13,23,36));
    SetBkMode(dc,TRANSPARENT);
    auto font=CreateFontW(-px(13),0,0,0,FW_NORMAL,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
    auto previous=SelectObject(dc,font);
    auto line=[&](int y,const std::string& text,COLORREF c){
        RECT r={px(15),px(y),px(337),px(y+23)};
        SetTextColor(dc,c);
        DrawTextW(dc,Wide(text).c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
    };
    const auto mint=RGB(132,239,215),white=RGB(234,242,253),soft=RGB(171,191,216);
    line(5,"GakuSRM    /    已选 "+std::to_string(s.count)+(s.quiet?"    描边关闭":"    描边开启"),mint);
    line(33,s.title,white);line(56,s.detail,soft);line(78,s.parent,soft);
    fill({px(10),px(106),px(342),px(187)},RGB(22,37,55));
    for(int i=0;i<3;i++)line(110+i*25,s.rows[i],i?white:mint);
    line(192,s.message,soft);
    const wchar_t* captions[]={s.enabled?L"停用拾取":L"启用拾取",L"下一候选",s.quiet?L"显示描边":L"隐藏描边",L"撤销"};
    for(int i=0;i<4;i++){
        auto r=Tile(i);
        fill(r,i==0&&s.enabled?RGB(26,72,72):RGB(31,51,73));
        SetTextColor(dc,i==3&&!s.canUndo?RGB(116,131,150):white);
        DrawTextW(dc,captions[i],-1,&r,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
    }
    BitBlt(screen,0,0,box.right,box.bottom,dc,0,0,SRCCOPY);
    SelectObject(dc,previous);DeleteObject(font);
    SelectObject(dc,old);DeleteObject(bmp);DeleteDC(dc);EndPaint(w,&ps);
}
constexpr UINT repaint=WM_APP+81;
LRESULT CALLBACK Proc(HWND w,UINT m,WPARAM a,LPARAM b){
    switch(m){
        case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:Paint(w);return 0;
        case repaint:InvalidateRect(w,nullptr,FALSE);return 0;
        case WM_DPICHANGED:{
            scale=HIWORD(a);auto r=(RECT*)b;
            SetWindowPos(w,HWND_TOPMOST,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOACTIVATE);
            InvalidateRect(w,nullptr,FALSE);return 0;
        }
        case WM_EXITSIZEMOVE:{
            RECT r{};if(GetWindowRect(w,&r)){saved={r.left,r.top};moved=true;}
            return 0;
        }
        case WM_LBUTTONUP:{
            POINT pt{(short)LOWORD(b),(short)HIWORD(b)};
            for(int i=0;i<4;i++){
                auto r=Tile(i);if(!PtInRect(&r,pt))continue;
                bool on,canUndo;
                {std::lock_guard lock(guard);on=pending.enabled;canUndo=pending.canUndo;}
                if(i!=3||canUndo)Queue(i==0?(on?"off":"on"):i==1?"next":i==2?"mute":"undo",0);
                break;
            }
            return 0;
        }
        case WM_DESTROY:window.store(nullptr);PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,m,a,b);
}
DWORD WINAPI Thread(void*){
    HMODULE module{};
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        reinterpret_cast<LPCWSTR>(&Thread),&module);
    WNDCLASSW cls{};
    cls.hInstance=module;cls.lpfnWndProc=Proc;cls.lpszClassName=L"GakuSRM.ModelMonitor";
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    if(!RegisterClassW(&cls)){failed=true;return 1;}
    POINT pt=saved;
    if(!moved)GetCursorPos(&pt);
    MONITORINFO info{sizeof(info)};
    GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&info);
    auto area=info.rcWork;
    const DWORD flags=WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
    const DWORD style=WS_CAPTION|WS_SYSMENU;
    HWND w=CreateWindowExW(flags,cls.lpszClassName,L"GakuSRM  ·  模型监视",style,
        area.left,area.top,350,270,nullptr,nullptr,module,nullptr);
    if(w&&!quit){
        auto dpi=(UINT(WINAPI*)(HWND))GetProcAddress(GetModuleHandleW(L"user32.dll"),"GetDpiForWindow");
        scale=dpi?int(dpi(w)):96;
        RECT r{0,0,px(352),px(266)};
        auto adjust=(BOOL(WINAPI*)(LPRECT,DWORD,BOOL,DWORD,UINT))GetProcAddress(GetModuleHandleW(L"user32.dll"),"AdjustWindowRectExForDpi");
        if(!adjust||!adjust(&r,style,FALSE,flags,scale))AdjustWindowRectEx(&r,style,FALSE,flags);
        int width=r.right-r.left,height=r.bottom-r.top;
        int x=std::clamp(moved?saved.x:area.right-width-16,area.left,std::max(area.left,area.right-width));
        int y=std::clamp(moved?saved.y:area.top+48,area.top,std::max(area.top,area.bottom-height));
        window=w;
        SetWindowPos(w,HWND_TOPMOST,x,y,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW);
        MSG msg{};
        while(!quit.load()){
            MsgWaitForMultipleObjects(0,nullptr,FALSE,100,QS_ALLINPUT);
            while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
                if(msg.message==WM_QUIT){quit=true;break;}
                TranslateMessage(&msg);DispatchMessageW(&msg);
            }
        }
        if(IsWindow(w))DestroyWindow(w);
    }else if(w)DestroyWindow(w);
    else failed=true;
    UnregisterClassW(cls.lpszClassName,module);
    return 0;
}
void Stop(){
    quit=true;
    if(auto w=window.load()){PostMessageW(w,WM_CANCELMODE,0,0);PostMessageW(w,WM_CLOSE,0,0);}
    if(worker){WaitForSingleObject(worker,INFINITE);CloseHandle(worker);worker=nullptr;}
}
void Set(bool on){
    if(!on){
        // Never wait on a modal resize/move loop during a game tick. Shutdown joins.
        quit=true;
        if(auto w=window.load()){PostMessageW(w,WM_CANCELMODE,0,0);PostMessageW(w,WM_CLOSE,0,0);}
        return;
    }
    if(worker&&WaitForSingleObject(worker,0)==WAIT_TIMEOUT)return;
    if(worker)CloseHandle(worker);
    quit=false;failed=false;
    {std::lock_guard lock(guard);pending={};}
    worker=CreateThread(nullptr,0,Thread,nullptr,0,nullptr);
    if(!worker)failed=true;
}
bool Covers(POINT pt){
    auto w=window.load();RECT r{};
    return w&&GetWindowRect(w,&r)&&PtInRect(&r,pt);
}
void UpdateSnapshot(uint64_t now){
    if(failed.exchange(false)){Report("模型监视窗口创建失败");Publish();}
    auto w=window.load();if(!w)return;
    static uint64_t due=0;
    if(now<due)return;
    due=now+125;
    Snapshot s;
    s.count=int(selected.size());s.enabled=mode;s.quiet=muted;s.canUndo=!undo.empty();
    s.title="等待选择模型";s.detail="在游戏中用 Ctrl + 右键点选";s.message=status;
    s.rows[0]="单选可查看局部位置、旋转和缩放";
    if(!selected.empty()){
        auto it=entities.find(*selected.begin());
        if(it!=entities.end()){
            auto& e=it->second;
            s.title=(e.label.empty()?e.name:e.label)+"   #"+std::to_string(it->first);
            s.detail=e.type+(e.hidden?"  ·  已隐藏":e.visible?"  ·  可见":"  ·  不可见")+(e.locked?"  ·  已锁定":"");
            s.parent="父节点   "+e.parent;
            if(s.count==1&&findById&&aliveMethod){
                auto t=Actors::Current();
                bool actor=!!t;
                if(!t)t=Studio::Transform(e);
                s.rows[0]="暂时无法读取局部变换";
                if(t)for(int i=0;i<3;i++){
                    Vec3 v{};
                    if(!Studio::api.read[i]||!Value(t,Studio::api.read[i],v)||!Studio::Equal(v,v,i))break;
                    char line[144]{};
                    std::snprintf(line,sizeof(line),"%s    X %.3f    Y %.3f    Z %.3f",
                        i==0?(actor?"角色位置":"位置"):i==1?"旋转":"缩放",v.x,v.y,v.z);
                    s.rows[i]=line;
                }
            }else if(s.count>1){
                int i=0;
                for(int id:selected)if(entities.contains(id)&&i<3){
                    s.rows[i++]="#"+std::to_string(id)+"   "+entities.at(id).name;
                    if(i==3)break;
                }
            }
        }
    }
    {std::lock_guard lock(guard);if(s==pending)return;pending=std::move(s);}
    PostMessageW(w,repaint,0,0);
}
}
