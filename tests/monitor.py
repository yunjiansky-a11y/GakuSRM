"""Run production snapshot code with a fake transform and a counted repaint sink."""
from pathlib import Path
import tempfile,subprocess
src=(Path(__file__).resolve().parents[1]/'src/Monitor.inl').read_text()
unit=r'''
#include <bits/stdc++.h>
using namespace std;
struct Vec3 {float x,y,z;};
struct Entity {string label,name,type,parent;bool hidden=false,visible=true,locked=false;};
map<int,Entity> entities;
set<int> selected;
vector<int> undo;
atomic<int> window{};
atomic<bool> failed{};
mutex guard;
int repaint=0,posts=0,reads=0;
bool mode=false,muted=false,findById=true,aliveMethod=true;
string status;
void Report(string s){status=s;}
void Publish(){}
void PostMessageW(int,int,int,int){posts++;}
namespace Actors {void* root{};void* Current(){return root;}}
namespace Studio {
struct {int read[3]={1,2,3};} api;
bool alive=true;
void* Transform(Entity& e){return alive?&e:nullptr;}
bool Equal(Vec3 a,Vec3 b,int){return a.x==b.x;}
}
float x=1;
bool Value(void*,int i,Vec3& v){reads++;v={x,float(i),-3};return true;}
'''
unit+=src[src.index('struct Snapshot'):src.index('std::atomic<HWND>')]
unit+='Snapshot pending;\n'+src[src.index('void UpdateSnapshot'):src.rfind('}')]
unit+=r'''
int main(){
    entities[-3]={"轮胎","Geo_tire0","MeshRenderer","prop"};
    selected={-3};
    UpdateSnapshot(100);assert(!posts&&!reads);
    window=1;UpdateSnapshot(101);
    assert(posts==1&&reads==3&&pending.title.find("#-3")!=string::npos);
    UpdateSnapshot(200);assert(reads==3);
    UpdateSnapshot(226);assert(posts==1&&reads==6);
    x=2;Actors::root=&x;UpdateSnapshot(351);
    assert(pending.rows[0].find("角色位置")!=string::npos&&pending.rows[0].find("2.000")!=string::npos);
    Actors::root=nullptr;Studio::alive=false;UpdateSnapshot(476);
    assert(reads==9&&pending.rows[1].empty());
    selected.insert(7);entities[7]=entities[-3];UpdateSnapshot(601);
    assert(pending.count==2&&pending.rows[1].starts_with("#7"));
    selected.clear();mode=muted=true;UpdateSnapshot(726);
    assert(!pending.count&&pending.enabled&&pending.quiet&&pending.parent.empty());
    window=0;UpdateSnapshot(851);assert(posts==5);
    puts("PASS monitor throttle, repaint suppression, actor, deleted target, multi, close");
}
'''
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['g++','-x','c++','-std=c++20','-fsanitize=undefined','-o',d+'/monitor','-'],input=unit.encode(),check=True)
    subprocess.run([d+'/monitor'],check=True)
