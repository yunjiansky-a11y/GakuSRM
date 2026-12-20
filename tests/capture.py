from pathlib import Path
import subprocess,tempfile
src=Path(__file__).resolve().parents[1]/'src'
s=(src/'InstanceCapture.inl').read_text()
s=s.replace('#include "InstanceGPU.inl"',r'''
namespace Seg {
bool Gpu(const Frame&,std::vector<int>&,std::string& stage){stage="mock";return false;}
}
''')
mock=r'''
#include <bits/stdc++.h>
using HWND=int;
using ULONGLONG=uint64_t;
struct Vec3{float x,y,z;};
struct SYSTEMTIME{int wYear=2026,wMonth=1,wDay=1,wHour=2,wMinute=3,wSecond=4,wMilliseconds=5;};
void GetLocalTime(SYSTEMTIME*){}
#include "Silhouette.inl"
std::wstring g_webAssetsDir=L"plugins/GakuSRM.UI";
int camera=1;
uint64_t now=1;
auto GetTickCount64(){return now;}
int GetId(int id){return id;}
std::string message;
void Report(std::string s){message=s;}
void Publish(){}
struct Geometry{Silhouette::Mesh native;bool valid=true;std::string reason;};
struct View{
    int mask=0,camera=::camera,attempts=0;
    bool explicitPick=false,canProject=true;
    struct {int right=64,bottom=64;} client;
    size_t transferLeft=0,trianglesLeft=1000;
    Silhouette::Matrix vp{};
    Silhouette::Viewport rect{0,0,64,64};
    std::map<int,Geometry> geometry;
    bool Open(int){for(int i=0;i<16;i+=5)vp.a[i]=1;return true;}
};
bool findById=true;
struct Entity{bool visible=true;std::string name="drum",label,parent,type="MeshRenderer";};
std::map<int,Entity> entities;
std::set<int> selected{1};
int scans=0;
bool Scan(int){++scans;return true;}
auto owner=std::this_thread::get_id();
Geometry& Shape(View& v,int id,Entity&,bool){
    assert(owner==std::this_thread::get_id());
    --v.attempts;
    auto& g=v.geometry[id];
    g.native={v.vp,{{-1,-1,0},{1,-1,0},{1,1,0}},{0,1,2}};
    return g;
}
'''
main=r'''
int main(){
 using namespace Seg;
 for(int i=1;i<=5;i++)entities[i]={};
 Request();Poll(0);assert(preparing&&!scans);
 now+=31000;Poll(0);assert(!preparing&&!job.valid());
 Request();Poll(1);assert(preparing&&afterId==2);
 ++camera;Poll(1);assert(!preparing&&!job.valid());
 Request();Poll(1);Request();assert(afterId==2);
 Poll(1);assert(afterId==4);
 entities.erase(5);Poll(1);assert(!preparing&&job.valid());
 entities.clear();job.wait();Poll(1);assert(!job.valid());
 assert(message.starts_with("CPU (mock)"));
 assert(std::filesystem::file_size(root/"20260101-020304-005"/"ids.i32")==64*64*4);
 puts("PASS focus timeout, camera change, duplicate, destroyed object, native async CPU fallback, output");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(['g++','-std=c++20','-pthread','-I',str(src),'-x','c++','-','-o','capture'],cwd=tmp,input=mock+s+main,text=True,check=True)
    subprocess.run(['./capture'],cwd=tmp,check=True)
