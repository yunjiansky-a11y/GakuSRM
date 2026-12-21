"""Simulate the host render boundary and layered window using production overlay code."""
from pathlib import Path
import tempfile, subprocess
src = Path(__file__).resolve().parents[1]/'src'
overlay = (src/'PickerOverlay.inl').read_text()
code = r"""
#include <bits/stdc++.h>
#include "GakuPlugin.h"
struct Vec3{float x,y,z;};
#include "Silhouette.inl"
#include "OutlineMask.inl"
using HWND=int;
struct POINT{int x,y;};
struct RECT{int left,top,right,bottom;};
struct SIZE{int w,h;};
struct BLENDFUNCTION{int a,b,c,d;};
enum {AC_SRC_OVER,AC_SRC_ALPHA,ULW_ALPHA,SW_SHOWNOACTIVATE};
int window,dc,width,height,draws,xpos,tid=1;
std::atomic<int> unityThread{1};
std::set<int> selected{3};
std::vector<uint32_t> data_;
uint32_t* pixels;
Silhouette::Buffer mask;
std::vector<uint32_t> scratch;
bool EqualRect(const RECT*a,const RECT*b){return !memcmp(a,b,sizeof(RECT));}
void OffsetRect(RECT*,int,int){}
bool Begin(int,int w,int h){width=w;height=h;data_.resize(w*h);pixels=data_.data();return true;}
bool UpdateLayeredWindow(int,void*,POINT*p,SIZE*,int,POINT*,int,BLENDFUNCTION*,int){
 assert(std::any_of(data_.begin(),data_.end(),[](auto c){return c!=0;}));
 ++draws;xpos=p->x;return true;
}
bool IsWindowVisible(int){return true;}
void ShowWindow(int,int){}
bool gameLine=false;
int opacity=100,pickRGB=0x39f3da,hoverRGB=0xffd265;
namespace WorldLine {int calls=0;template<class T>void Sync(T&){++calls;}}
void HideWindow(){}
void Conceal(){}
void DestroySurface(){}
int GetCurrentThreadId(){return tid;}
int GameWindow(){return 1;}
bool ClientToScreen(int,POINT*){return true;}
void Log(const char*,...){}
Silhouette::Matrix camera;
struct View{
 Silhouette::Matrix vp;
 Silhouette::Viewport rect{0,0,1024,512};
 RECT client{0,0,1024,512};
 int mask=-1;bool canProject=true;
 bool Open(int){vp=camera;return true;}
};
struct {bool ready=true;} g_api;
GakuRenderFrameBinding cb{};
GakuStatus subscribe(void*,const GakuRenderFrameBinding*b){cb=*b;return GAKU_OK;}
GakuStatus cancel(void*){cb={};return GAKU_OK;}
GakuStatus query(void*,const char*,int,int,GakuRenderFrameService*s){
 s->registerObserver=subscribe;s->unregisterObserver=cancel;return GAKU_OK;
}
struct Host{void* hostContext{};decltype(&query) queryService=query;} host;
Host* g_host=&host;
bool alive=true;
float pose=0;
bool RefreshPose(int id,Silhouette::Mesh& mesh,int){
 assert(id==3);mesh.model.a[12]=pose;return alive;
}
namespace Actors{bool active=false;int held=0;bool Holding(){return active;}void Maintain(){if(active)++held;}}
namespace Overlay {
""" + overlay[overlay.index('struct ItemMesh'):] + r"""
int main(){
 using namespace Overlay;
 for(int i=0;i<16;i+=5)camera.a[i]=1;
 Snapshot s;s.owner=1;
 s.items.push_back({3,true,{camera,{{-.25,-.25,0},{.25,-.25,0},{0,.25,0}},{0,1,2}}});
 Submit(s);Pump();assert(draws==1&&cb.onBeforeRender);
 int x=xpos;
 cb.onBeforeRender(nullptr,1);assert(draws==1);
 for(int i=1;i<=60;i++){
  Pump();camera.a[12]=i/256.f;
  cb.onBeforeRender(nullptr,1);assert(draws==1+i&&xpos==x+2*i);
 }
 Submit(s);Pump();cb.onBeforeRender(nullptr,1);assert(draws==61);
 camera.a[12]=0;tid=2;cb.onBeforeRender(nullptr,1);assert(draws==61);
 tid=1;Pump();Pump();assert(draws==62&&xpos==x);
 Hide();cb.onBeforeRender(nullptr,1);s.items[0].animated=true;Submit(s);
 for(int i=1;i<=60;i++){
   Pump();pose=i/256.f;cb.onBeforeRender(nullptr,1);
   assert(draws==62+i&&xpos==x+2*i);
 }
 alive=false;Pump();cb.onBeforeRender(nullptr,1);assert(!current.owner&&draws==122);
 puts("PASS 60 pose updates with fixed camera, lost renderer");
 gameLine=true;alive=true;pose=0;Submit(s);Actors::active=true;
 for(int i=0;i<60;i++){
   camera.a[12]=i/256.f;Pump();cb.onBeforeRender(nullptr,1);
   assert(WorldLine::calls==i+1&&draws==122);
 }
 assert(Actors::held==60);tid=2;cb.onBeforeRender(nullptr,1);tid=1;assert(Actors::held==60);
 gameLine=false;Pump();cb.onBeforeRender(nullptr,1);
 assert(draws==123&&WorldLine::calls==60);
 puts("PASS 60 entity frames without layered window, manual toggle");
 Stop();assert(!cb.onBeforeRender);
 puts("PASS 60 render frames, stationary reuse, thread guard, tick fallback, unregister");
}
"""
with tempfile.TemporaryDirectory() as d:
    exe=Path(d)/'sync'
    subprocess.run(['g++','-std=c++20','-I',str(src),'-fsanitize=undefined','-x','c++','-','-o',str(exe)],input=code,text=True,check=True)
    subprocess.run([exe],check=True)
