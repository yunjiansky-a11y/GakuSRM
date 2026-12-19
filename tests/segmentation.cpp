#include <bits/stdc++.h>
struct Vec3 {float x,y,z;};
#include "../src/Silhouette.inl"
#include "../src/InstanceMap.inl"
#ifdef _WIN32
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include "../src/InstanceGPU.inl"
#endif
using namespace Seg;
int main(){
    assert(SizeOK(3840,2160)&&!SizeOK(8000,8000)&&!SizeOK(0,1));
    Silhouette::Matrix eye{};
    for(int i=0;i<16;i+=5)eye.a[i]=1;
    Frame f{128,80,eye,{16,8,96,64},{}};
    auto add=[&](int id,float z,float scale,bool selected){
        Silhouette::Mesh m{eye,{{-scale,-scale,z},{scale,-scale,z},{scale,scale,z},{-scale,scale,z}},{0,1,2,0,2,3}};
        f.objects.push_back({id,"same","鼓","a\"\n","MeshRenderer",selected,m,{}});
    };
    add(-2147483601,-.5,.5,true);add(2147483602,.5,1,false);
    add(3,.9,.25,false);add(5,-.99,1,false);f.objects.back().skipped="unreadable";
    auto ids=Cpu(f);
    assert(ids[0]==0&&ids[8*128+16]==2&&ids[40*128+64]==1);
    assert(std::count(ids.begin(),ids.end(),1)==48*32);
    assert(std::count(ids.begin(),ids.end(),2)==96*64-48*32);
    assert(ToGpu({0,0,-1,1},1).pos.z==0&&ToGpu({0,0,1,1},2).pos.z==1);
#ifdef _WIN32
    std::vector<int> gpu;std::string stage;
    if(!Gpu(f,gpu,stage)){std::cerr<<"D3D11 failed at "<<stage;return 2;}
    assert(gpu==ids);
#endif
    auto result=Export(f,ids,"CPU",[](auto path,auto p,size_t n){
        std::ofstream out(path,std::ios::binary);out.write((const char*)p,n);assert(out);
    });
    assert(result.drawn==2&&result.missing==1&&ids[40*128+64]==-2147483601);
    std::swap(f.objects[0],f.objects[1]);assert(Cpu(f)[40*128+64]==2);
    std::cout<<"PASS depth, occlusion, viewport, labels, masks, projection\n";
}
