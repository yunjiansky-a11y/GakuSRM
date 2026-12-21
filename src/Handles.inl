#include "HandleMath.inl"
namespace Handles {
HWND layer{};
Frame frame{};
int hot=-1,axis=-1,kind=0,id=0;
uint64_t generation=0,token=0;
float startValue{},lastValue{};
Vec3 startVector{};
unsigned startAxes=0;
bool startedWorld=false,startedActor=false;
POINT origin{};
int lastMode=-1;
POINT lastScreen{};
constexpr int radius=112;
constexpr wchar_t cls[]=L"GakuSRM.TransformAxes";
LRESULT CALLBACK Paint(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCHITTEST)return HTTRANSPARENT;
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_ERASEBKGND)return 1;
    if(msg!=WM_PAINT)return DefWindowProcW(wnd,msg,wp,lp);
    PAINTSTRUCT ps{};auto dc=BeginPaint(wnd,&ps);
    RECT r{0,0,radius*2,radius*2};FillRect(dc,&r,(HBRUSH)GetStockObject(BLACK_BRUSH));
    SetBkMode(dc,TRANSPARENT);SetTextAlign(dc,TA_CENTER|TA_TOP);
    auto old=SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
    const COLORREF colors[]={RGB(255,87,94),RGB(78,236,145),RGB(89,164,255)};
    for(int i=0;i<3;i++){
        auto a=frame.axes[i];if(!a.pixels)continue;
        COLORREF c=i==hot?RGB(255,227,98):colors[i];
        int x=radius+int(a.x*80),y=radius+int(a.y*80);
        for(int pass=0;pass<2;pass++){
            auto pen=CreatePen(PS_SOLID,pass?3:6,pass?c:RGB(20,26,40));
            auto prev=SelectObject(dc,pen);
            MoveToEx(dc,radius,radius,nullptr);LineTo(dc,x,y);
            if(handleMode==1){
                for(int s:{-1,1}){
                    MoveToEx(dc,x,y,nullptr);LineTo(dc,x-int(12*a.x+s*6*a.y),y-int(12*a.y-s*6*a.x));
                }
            }else{
                auto brush=SelectObject(dc,GetStockObject(NULL_BRUSH));
                if(handleMode==2)Ellipse(dc,x-6,y-6,x+7,y+7);
                else Rectangle(dc,x-5,y-5,x+6,y+6);
                SelectObject(dc,brush);
            }
            SelectObject(dc,prev);DeleteObject(pen);
        }
        SetTextColor(dc,c);
        TextOutW(dc,radius+int(97*a.x),radius+int(97*a.y)-7,L"XYZ"+i,1);
    }
    SelectObject(dc,old);EndPaint(wnd,&ps);return 0;
}
void Hide(){if(IsWindow(layer)&&IsWindowVisible(layer))ShowWindow(layer,SW_HIDE);}
void Stop(){
    if(IsWindow(layer))DestroyWindow(layer);
    layer=nullptr;axis=-1;lastMode=-1;
    UnregisterClassW(cls,GetModuleHandleW(nullptr));
}
bool Show(HWND owner,POINT pos,Frame next,int hit){
    if(!IsWindow(layer)||GetWindow(layer,GW_OWNER)!=owner){
        Stop();WNDCLASSW wc{};wc.lpfnWndProc=Paint;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=cls;
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
        layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
            cls,L"",WS_POPUP,0,0,radius*2,radius*2,owner,nullptr,wc.hInstance,nullptr);
        if(!layer||!SetLayeredWindowAttributes(layer,RGB(0,0,0),255,LWA_COLORKEY)){Stop();return false;}
    }
    POINT screen{pos.x+next.x-radius,pos.y+next.y-radius};
    bool show=!IsWindowVisible(layer);
    bool repaint=show||hot!=hit||lastMode!=handleMode;
    for(int i=0;i<3;i++){
        auto a=frame.axes[i],b=next.axes[i];
        repaint|=int(a.x*1000)!=int(b.x*1000)||int(a.y*1000)!=int(b.y*1000);
    }
    frame=next;hot=hit;lastMode=handleMode;
    if(show||lastScreen.x!=screen.x||lastScreen.y!=screen.y){
        if(!SetWindowPos(layer,HWND_TOP,screen.x,screen.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW))return false;
        lastScreen=screen;
    }
    if(repaint)RedrawWindow(layer,nullptr,nullptr,RDW_INVALIDATE|RDW_UPDATENOW);
    return true;
}
Axis direction{};
bool Tick(HWND win,bool allowed,POINT pt,bool press,bool down,bool fine,bool escape){
    bool was=axis>=0;
    auto cancel=[&](){axis=-1;Hide();return was;};
    if(!handleMode&&!layer)return false;
    if(!handleMode||!allowed||!win||!findById||!transformMatrix||selected.size()!=1||!entities.contains(*selected.begin()))return cancel();
    int target=*selected.begin();auto& e=entities.at(target);
    auto actor=Actors::Current();
    if(e.locked||e.hidden||!e.visible||(!actor&&(e.type!="MeshRenderer"||(e.blocked&&!g_ignoreProtection.load()))))return cancel();
    if(was&&startedActor!=bool(actor))return cancel();
    if(was&&(id!=target||generation!=e.generation||kind!=handleMode-1||startedWorld!=worldSpace))return cancel();
    auto t=actor?actor:Studio::Transform(e);auto parent=t?Invoke(t,g_parent,nullptr):nullptr;
    View v;Frame next{};Silhouette::Matrix model{},basis{};POINT pos{};
    if((!parent&&!actor)||!v.Open(win)||!v.canProject||!ClientToScreen(win,&pos)||
       !Value(t,transformMatrix,model)||((handleMode==3||parent)&&!Value(handleMode==3?t:parent,transformMatrix,basis))||
       !Silhouette::Finite(model.mul({0,0,0,1})))return cancel();
    if((worldSpace&&handleMode==1)||(!parent&&handleMode!=3)){basis={};for(int i:{0,5,10,15})basis.a[i]=1;}
    if(!ProjectAxes(v.vp,model,basis,v.rect,next))return cancel();
    int hit=was?axis:HitAxis(next,pt.x,pt.y);
    if(!Show(win,pos,next,hit)){
        if(lastMode!=-2){lastMode=-2;Report("手柄窗口不可用，请用面板调整数值");Publish();}
        return cancel();
    }
    if(!was&&press&&hit>=0&&!escape){
        kind=handleMode-1;Vec3 vec{};
        if(!Studio::api.read[kind]||!Value(t,Studio::api.read[kind],vec))return true;
        axis=hit;id=target;generation=e.generation;origin=pt;direction=frame.axes[axis];
        startAxes=actor?Actors::HeldAxes(kind):0;
        startedActor=bool(actor);startVector=vec;startedWorld=worldSpace;
        startValue=lastValue=Studio::Component(vec,axis);token=++sequence;
    }
    if(axis<0)return hit>=0;
    if(actor&&escape){
        if(Actors::CancelDrag(kind,startVector,startAxes))Report("已取消角色拖动");
        axis=-1;Publish();return true;
    }
    float value=escape?startValue:startValue+Arrange::Snap(Delta(direction,pt.x-origin.x,pt.y-origin.y,kind,fine),kind);
    if(std::isfinite(value)&&value!=lastValue){
        auto saved=gesture;gesture=token;
        auto cmd="prop"+std::to_string(kind)+std::to_string(axis)+"=";
        Vec3 v=startVector;
        bool ok=false;
        if(actor){
            Vec3 previous=startVector;
            float lastDelta=lastValue-startValue;
            if(kind==0)Arrange::Translate(t,previous,axis,lastDelta);
            else if(kind==2)Actors::Scale(previous,lastDelta);
            else Actors::Axis(previous,axis)=lastValue;
            float delta=value-startValue;
            if(kind==0)ok=Arrange::Translate(t,v,axis,delta)&&Actors::Write(0,v,previous);
            else{
                if(kind==2){if(!Actors::Scale(v,delta)){gesture=saved;axis=-1;Publish();return true;}}
                else (axis==0?v.x:axis==1?v.y:v.z)=value;
                ok=Actors::Write(kind,v,previous);
            }
        }else ok=kind==0&&worldSpace?
            Arrange::Translate(t,v,axis,value-startValue)&&Studio::Adjust(cmd,id,&v):
            Studio::Adjust(cmd+std::to_string(value),id);
        gesture=saved;lastValue=value;
        if(!ok)axis=-1;
        Studio::SyncValues();Publish();
    }
    if(!down||escape)axis=-1;
    return true;
}
}
