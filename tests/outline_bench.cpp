#include <algorithm>
#include <vector>
#include <set>
#include <cmath>
#include <cstdint>
#include <cassert>
#include <cstdio>
#include <chrono>
struct Vec3 {float x,y,z;};
#include "../src/Silhouette.inl"
#include "../src/OutlineMask.inl"
using namespace Silhouette;
int main(){
    Buffer old;
    OutlineMask mask;
    for(int w:{1,63,64,65,129,1920}){
        mask.reset(w,20);
        for(int y=0;y<20;y++)mask.span(y,-1,w);
        std::vector<uint32_t> p(w*20);
        assert(!mask.paint(p.data(),0x39f3da));
    }
    constexpr int w=1920,h=1080;
    std::vector<uint32_t> a(w*h),b(w*h);
    std::vector<Face> tris;
    auto box=[&](float x,float y,float r,float end){
        Vec3 p{x,y,0},q{r,y,0},s{r,end,0},t{x,end,0};
        tris.push_back({p,q,s});tris.push_back({p,s,t});
    };
    box(32,10,1888,420);box(32,660,1888,1070);box(32,420,780,660);box(1140,420,1888,660);
    auto before=[&]{
        old.resize(w,h);
        for(auto f:tris)old.draw(f,1);
        assert(old.paint(a.data(),0,{1}));
    };
    auto after=[&]{
        mask.reset(w,h);
        for(auto f:tris)mask.triangle(f);
        assert(mask.paint(b.data(),0x39f3da));
    };
    before();after();assert(a==b);
    auto bench=[](auto f){
        std::vector<double> times;
        for(int i=0;i<21;i++){
            auto t=std::chrono::steady_clock::now();f();
            times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count());
        }
        std::sort(times.begin(),times.end());return times[10];
    };
    printf("1920x1080 mask+edges, 21 runs: old %.3f ms new %.3f ms (median)\n",bench(before),bench(after));
    // A camera pan moves both edges and the hole. No old coverage survives.
    tris.clear();box(500,100,720,240);after();assert(!b[10*w+32]&&b[100*w+510]);
    tris.clear();box(1000,110,1220,250);after();assert(!b[100*w+510]&&b[110*w+1010]);
    puts("PASS boundaries, hole, edge colours, moving footprint");
}
