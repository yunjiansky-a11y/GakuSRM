#include <bits/stdc++.h>
struct Vec3{float x,y,z;};
#include "../src/Silhouette.inl"
#include "../src/InstanceMap.inl"
bool failDraw=false;
int initCount=0;
namespace Seg {
struct Pipeline {
    bool Init(int w,int h,std::string&){++initCount;return w==1&&h==1;}
    bool Draw(const Frame& f,std::vector<int>& result,std::string&){
        if(failDraw)return false;
        result=Cpu(f);return true;
    }
};
}
struct Root{bool get(){return true;}};
struct Entity{uint64_t generation=1;bool locked=false;Root root;};
struct Hit{int id;};
struct POINT{int x,y;};
struct Geometry{Silhouette::Mesh native;};
struct View{
    Silhouette::Matrix vp{};
    Silhouette::Viewport rect{16,8,96,64};
    std::map<int,Geometry> geometry;
    int camera=9;
    bool uncertain=false;
};
std::map<int,Entity> entities{{-5,{}},{8,{}}};
std::vector<Hit> hits;
std::set<int> selected;
bool gpuPick=true,findById=true;
int g_cameraMain=9,painted=0;
size_t hitIndex=0;
int GetId(int id){return id;}
int Invoke(void*,int id,void*){return id;}
uint64_t GetTickCount64(){return 10;}
void Report(std::string){}
void Log(const char*,...){}
void Publish(){}
void Choose(bool add){if(!add)selected.clear();selected.insert(hits.at(hitIndex).id);}
void ForgetCandidates(){hits.clear();}
#define index hitIndex
#include "../src/PixelPick.inl"
#undef index
int main(){
    View v;
    for(int i=0;i<16;i+=5)v.vp.a[i]=1;
    for(auto [id,z]:std::map<int,float>{{-5,.5f},{8,-.5f}})
        v.geometry[id].native={v.vp,{{-.5f,-.5f,z},{.5f,-.5f,z},{0,.5f,z}},{0,1,2}};
    auto run=[&]{
        hits={{-5},{8}};
        assert(PixelPick::Start(v,{64,40},false));
        PixelPick::job.wait();
    };
    run();assert(PixelPick::Poll(false)&&selected.contains(8));
    run();assert(!PixelPick::Poll(true)&&selected.empty()&&hits.empty());
    run();++entities[8].generation;assert(PixelPick::Poll(false)&&selected.empty());
    run();++g_cameraMain;assert(PixelPick::Poll(false)&&selected.empty());--g_cameraMain;
    failDraw=true;run();assert(PixelPick::Poll(false)&&selected.contains(-5)&&initCount==1);
    v.uncertain=true;assert(!PixelPick::Start(v,{64,40},false));
    PixelPick::Stop();
    puts("PASS shifted one-pixel target, depth, reuse, cancellation, identity, camera, fallback");
}
