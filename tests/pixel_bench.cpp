#include <bits/stdc++.h>
struct Vec3{float x,y,z;};
#include "../src/Silhouette.inl"
using namespace Silhouette;
int main(){
    Mesh m;
    for(int i=0;i<16;i+=5)m.model.a[i]=1;
    constexpr unsigned n=200;
    for(unsigned y=0;y<=n;y++)for(unsigned x=0;x<=n;x++)
        m.vertices.push_back({x*2.f/n-1,y*2.f/n-1,.1f*std::sin(x*.1f)});
    for(unsigned y=0;y<n;y++)for(unsigned x=0;x<n;x++){
        unsigned a=y*(n+1)+x,b=a+n+1;
        m.indices.insert(m.indices.end(),{a,a+1,b,b,a+1,b+1});
    }
    Viewport r{0,132,1920,816};
    auto bench=[&](bool fast){
        double total=0;
        std::vector<double> times;
        for(int i=0;i<41;i++){
            float x=500.5f+13*i,y=300.5f+5*i;
            auto start=std::chrono::steady_clock::now();
            float z=2;
            if(fast)z=PixelDepth(m,m.model,r,x,y);
            else{
                std::vector<Face> faces;
                Project(m,m.model,r,[&](auto f){faces.push_back(f);});
                for(auto& f:faces){
                    float q;if(Contains(f,x,y,q))z=std::min(z,q);
                }
            }
            times.push_back(std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count());
            assert(z<1);total+=z;
        }
        std::sort(times.begin(),times.end());
        printf("%s 80k triangles median %.3f ms\n",fast?"pixel":"all",times[20]);
        return total;
    };
    auto old=bench(false),current=bench(true);assert(current==old);
}
