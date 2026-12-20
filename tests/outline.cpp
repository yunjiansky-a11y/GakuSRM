// Native rendering fixture. Uses the same projection, ID/depth buffer and BGRA
// edge pass as the DLL. Writes a PPM to stdout, no game files required.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <set>
#include <vector>
#include <cassert>
struct Vec3{float x,y,z;};
#include "../src/Silhouette.inl"
using namespace Silhouette;
int main(){
    constexpr int w=820,h=320;
    Matrix m{};for(int i=0;i<4;i++)m.a[i*5]=1;
    Buffer buf;assert(buf.resize(w,h));
    const float tau=6.283185307f;
    for(int j=0;j<2;j++){
        Mesh ring;ring.model=m;
        const int n=144,k=40;
        for(int i=0;i<n;++i)for(int b=0;b<k;++b){
            float u=tau*i/n,v=tau*b/k;
            float r=86+31*std::cos(v),x=r*std::cos(u),y=r*std::sin(u),z=31*std::sin(v);
            float x1=.70f*x+.714f*z;
            ring.vertices.push_back({2*(205+j*410+.866f*x1-.5f*y)/w-1,2*(.5f*x1+.866f*y)/h,(-.714f*x+.7f*z)/160});
            unsigned a=i*k+b,c=((i+1)%n)*k+b,d=i*k+(b+1)%k,e=((i+1)%n)*k+(b+1)%k;
            ring.indices.insert(ring.indices.end(),{a,c,d,c,e,d});
        }
        Project(ring,m,{0,0,w,h},[&](Face f){buf.draw(f,j?9:-5);});
    }
    std::vector<uint32_t> out(w*h);assert(buf.paint(out.data(),-5,{9}));
    assert(!buf.ids[160*w+205]&&!buf.ids[160*w+615]);
    printf("P6\n%d %d\n255\n",w,h);
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        int i=y*w+x;
        float shade=0;
        if(buf.ids[i]){
            auto depth=[&](int offset){return buf.ids[i+offset]?buf.depth[i+offset]:buf.depth[i];};
            float nx=80*(depth(1)-depth(-1)), ny=80*(depth(w)-depth(-w));
            float len=std::sqrt(nx*nx+ny*ny+1);
            float diff=std::max(0.f,(-.52f*nx-.75f*ny+.40f)/len);
            shade=23+91*diff+88*std::pow(diff,16.f)+30*(1-1/len);
        }
        unsigned q=out[i],a=q>>24;
        for(int k=2;k>=0;k--){
            int bg=buf.ids[i]?int(shade*(1.2f-.20f*k))+9*(2-k):int(32-8*k-8.f*y/h);
            putchar(std::min(255,int(((q>>(k*8))&255)+bg*(255-a)/255)));
        }
    }
}
