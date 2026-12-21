"""Compile the production picker against a deterministic mock of Unity objects."""
from pathlib import Path
import tempfile,subprocess
base=Path(__file__).resolve().parents[1]
s=(base/'src/InstancePicker.inl').read_text()
s=s.replace('namespace Project { std::string State(); }','namespace Project { std::string State(){return "[]";} }')
s=s.replace('namespace Ink { std::string State(); }','namespace Ink { std::string State(){return "[100,0,0]";} }')
s=s.replace('#include "EditHistory.inl"',(base/'src/EditHistory.inl').read_text())
s=s[:s.index('    HWND GameWindow()')]+'}\n'
s=s[:s.index('    void *coreModule')]+s[s.index('    template<class F>'):]
mock=r'''
#include <bits/stdc++.h>
#include <cassert>
using LONG=int32_t;
using ULONGLONG=unsigned long long;
using HWND=void*;
struct RECT{LONG left,top,right,bottom;};
struct POINT{LONG x,y;};
struct Vec3{float x,y,z;};
bool GetClientRect(HWND,RECT*){return false;}
bool IntersectRect(RECT*,RECT*,RECT*){return false;}
ULONGLONG GetTickCount64(){return 1;}
void Log(const char*,...){}
struct Obj {int id;bool enabled=true,alive=true;float z=5;};
struct FrameObjects { static void Observe(int,void*){} };
struct Root {
    Obj* p;
    Root(void* o):p((Obj*)o){}
    void* get()const{return p->alive?p:nullptr;}
};
struct Arr {uintptr_t header[4];void* data[8];} arr{};
uint64_t storage[64]{};
struct API {void* arrayNew(void*,size_t n){assert(n+32<=sizeof(storage));storage[3]=n;return storage;}void* findAll=&arr;uintptr_t arrayLength(void* a){return static_cast<uintptr_t*>(a)[3];}}g_api;
Obj group{901},scene{902};void *g_parent=&group;void *rootBone{},*skinMesh{},*findById{},*g_getTransform{},*g_worldToScreen{},*g_cameraMain{},*aliveMethod{};
std::atomic<bool> g_ignoreProtection{};
std::map<std::string,std::pair<std::string,std::string>> g_nameMap;
void* objectClassOf(void* p){return p;}
const char* classNameOf(void*){return "MeshRenderer";}
bool GetActive(void*){return true;}
bool IsProtectedName(std::string){return false;}
int GetId(void* o){return ((Obj*)o)->id;}
std::string GetName(void* o){return o==&group?"mdl_prp_test":"duplicate";}
std::string GetParentName(void*){return "parent";}
std::string ModelLabel(std::string){return "道具";}
std::string JsonEscape(const std::string& s){return s;}
void* Invoke(void*,void*,void**,bool* =nullptr);
void* g_byteClass{};
int copies{},disposed{};
bool copyFails=false;
template<class T> bool Value(void*,void*,T&,void** =nullptr);
'''
s=s.replace('#include "Silhouette.inl"',(base/'src/Silhouette.inl').read_text())
s=s.replace('#include "PickerViewport.inl"',(base/'src/PickerViewport.inl').read_text())
rb=(base/'src/StaticReadback.inl').read_text()
rb=rb[:rb.index('    void Bind(')]+rb[rb.index('    struct Entry'):]
s=s.replace('#include "StaticReadback.inl"',rb)
# Exercise the production command branch and buffer sizing without Windows services.
web=(base/'src/GakuSRM.cpp').read_text()
handler=web[web.index('GakuStatus WebHandleMessage('):]
rpc='using GakuStatus=int; constexpr int GAKU_OK=0,GAKU_E_SIZE=-3,GAKU_E_INVALID_ARGUMENT=-1;\n'
rpc+=web[web.index('long long JsonInt('):web.index('std::vector<int> JsonIds(')]
rpc+=handler[:handler.index('if (method == "picker.state")')]
rpc+=handler[handler.index('else if (method == "picker.command")')+5:handler.index('else if (method == "scene.list")')]
rpc+=handler[handler.index('std::string response ='):handler.index('return GAKU_OK;')]+ 'return GAKU_OK;}\n'
test=r'''
using namespace Picker;
template<class T>struct Array{
    uintptr_t header[4]{};
    T data[128]{};
};
Array<Vec3> front,back;
Array<unsigned> ring,quad;
bool unreadable=false;
Obj tmp{-5};
int destroyed=0,indicesRead=0;
bool bakeOk=true;
Silhouette::Matrix identity(){
    Silhouette::Matrix m;
    for(int i=0;i<4;++i)m.a[i*5]=1;
    return m;
}
void square(Array<Vec3>& v,Array<unsigned>& k,float l,float t,float r,float b){
    unsigned q=v.header[3];
    for(auto p:{Vec3{l,t,0},Vec3{r,t,0},Vec3{l,b,0},Vec3{r,b,0}})v.data[v.header[3]++]=p;
    for(auto i:{0,1,2,1,3,2}) k.data[k.header[3]++]=q+i;
}
void* Invoke(void* obj,void* method,void** args,bool* succeeded) {
    if(method&&method==bake2){assert(args&&!*(bool*)args[1]);*succeeded=bakeOk;return nullptr;}
    if(method&&method==bake){assert(!bake2);*succeeded=bakeOk;return nullptr;}
    if(method&&method==destroy){++destroyed;return nullptr;}
    if(method&&method==triangles)++indicesRead;
    auto& g=Readback::api;
    if(method&&method==g.vb)return &front;
    if(method&&method==g.ib)return &ring;
    if(method&&method==g.dispose){++disposed;return nullptr;}
    if(method&&method==g.data){
        ++copies;*succeeded=!copyFails;
        memcpy((uint8_t*)args[0]+32,(uint8_t*)obj+32,storage[3]);
        return nullptr;
    }
    if(method==g_parent)return obj==&scene?nullptr:obj==&group?&scene:&group;
    if(method==&arr)return &arr;
    if(method==ownerMethod || method==componentMethod || method==meshMethod || method==g_getTransform)return obj;
    if(method==vertices)return ((Obj*)obj)->id==-5?&front:&back;
    if(method==triangles)return ((Obj*)obj)->id==-5?&ring:&quad;
    if(method==setter)((Obj*)obj)->enabled=*(bool*)args[0];
    return nullptr;
}
template<class T> bool Value(void* o,void* m,T& out,void** args){
    auto& g=Readback::api;
    if constexpr(std::is_integral_v<T>){
        if(m&&g.ready){
            if(m==g.nv){out=front.header[3];return true;}
            if(m==g.count){out=((uintptr_t*)o)[3];return true;}
            if(m==g.stride){out=o==&front?12:4;return true;}
            if(m==g.dim){out=3;return true;}
            if(m==g.indexFmt||m==g.sub){out=1;return true;}
            if(m==g.num){out=ring.header[3];return true;}
            if(m==g.topology||m==g.base||m==g.start||m==g.stream||m==g.offset||m==g.fmt){out=0;return true;}
        }
    }
    if constexpr(std::is_same_v<T,Silhouette::Matrix>){
        out=identity();out.a[14]=((Obj*)o)->z;return true;
    }
    if constexpr(std::is_same_v<T,bool>){
        if(m&&m==aliveMethod){out=true;return true;}
        if(m==readable){out=!unreadable||((Obj*)o)->id!=-5;return true;}
        if(m==enabledMethod){out=((Obj*)o)->enabled;return true;}
    }
    if constexpr(std::is_same_v<T,Bounds>){
        out={{0,0,((Obj*)o)->z},{1,1,1}};return true;
    }
    if constexpr(std::is_same_v<T,Ray>){
        auto pt=*(Vec3*)args[0];out={{pt.x/50-1,pt.y/50-1,0},{0,0,1}};return true;
    }
    return false;
}
int main(){
    const char* request=R"({"id":123,"method":"picker.command","params":{"action":"remove","target":-5}})";
    char response[129]{};uint32_t size=0;
    assert(WebHandleMessage(nullptr,request,0,nullptr,&size)==GAKU_E_SIZE&&size==128);
    assert(WebHandleMessage(nullptr,request,127,response,&size)==GAKU_E_SIZE&&queue.empty());
    assert(WebHandleMessage(nullptr,request,128,response,&size)==GAKU_OK&&queue.size()==1&&queue.back().second==-5);
    assert(strstr(response,R"("ok":true)"));
    queue.clear();
    for(int i=0;i<32;++i)assert(Queue("remove",i));
    assert(WebHandleMessage(nullptr,request,128,response,&size)==GAKU_OK);
    assert(strstr(response,R"("ok":false)")&&strstr(response,"picker_queue_full"));
    assert(!Queue("hide",1));
    assert(Queue("multiEnd",22)&&Queue("propEnd",2)&&Queue("restore",0));
    assert(!Queue("restore",0)&&queue.size()==35);
    assert(queue.front().second==0&&queue.back().first=="restore");
    queue.clear();
    for(int i=0;i<100;++i)assert(Queue("delta:"+std::to_string(i),1));
    assert(queue.size()==1&&queue.back().first=="delta:99");
    queue.clear();
    puts("PASS bounded command queue, recovery slots and delta coalescing");
    ownerMethod=&ownerMethod;setter=&setter;enabledMethod=&enabledMethod;rendererType=&rendererType;
    filterType=&filterType;componentMethod=&componentMethod;meshMethod=&meshMethod;
    g_getTransform=&g_getTransform;rendererMatrix=&rendererMatrix;
    vertices=&vertices;triangles=&triangles;readable=&readable;
    square(front,ring,-.8f,-.8f,-.2f,.8f);square(front,ring,.2f,-.8f,.8f,.8f);
    square(front,ring,-.2f,-.8f,.2f,-.2f);square(front,ring,-.2f,.2f,.2f,.8f);
    square(back,quad,-.8f,-.8f,.8f,.8f);
    Obj a{-5},b{8,true,true,9},disabled{4,false},reused{-5};
    arr.header[3]=3;arr.data[0]=&a;arr.data[1]=&b;arr.data[2]=&disabled;
    assert(Scan(-1));
    View view; view.w=view.h=view.client.right=view.client.bottom=100;
    view.vp=identity();view.vp.a[10]=.1f;
    view.viewport={0,0,100,100};view.rect={0,0,100,100};view.canProject=true;
    aliveMethod=&aliveMethod;meshClass=&meshClass;meshCtor=&meshCtor;bake=&bake;destroy=&destroy;
    allocate=[](void*)->void*{return &tmp;};
    Silhouette::Mesh animated;
    assert(LoadSkin(&a,animated));int before=indicesRead;
    bake2=&bake2;
    float initial=front.data[0].x;
    for(int i=0;i<60;i++){
        front.data[0].x=initial+i*.001f;
        assert(RefreshPose(-5,animated,-1)&&animated.vertices[0].x==front.data[0].x);
    }
    front.data[0].x=initial;
    bakeOk=false;assert(!RefreshPose(-5,animated,-1));bakeOk=true;
    animated.vertices.pop_back();assert(!RefreshPose(-5,animated,-1));
    assert(destroyed==63&&indicesRead==before);
    std::optional<Root> cache;Silhouette::Mesh cached;assert(LoadSkin(&a,cached,false,&cache));
    for(int k=0;k<60;k++)assert(RefreshPose(-5,cached,-1,&cache));
    assert(cache&&destroyed==63);
    a.alive=false;assert(!RefreshPose(-5,animated,-1));a.alive=true;
    puts("PASS pose refresh, indices reused, topology guard, failed bake, destroyed object");
    auto through=Trace(view,{50,50});
    assert(through.size()==1&&through[0].id==8);
    for(int y=0;y<100;y+=3)for(int x=0;x<100;x+=3){
        auto ref=Trace(view,{x,y});
        auto opt=Trace(view,{x,y},true);
        assert(ref.size()==opt.size());
        for(size_t k=0;k<ref.size();k++)assert(ref[k].id==opt[k].id&&ref[k].t==opt[k].t);
    }
    puts("PASS 1156 pixel queries against full projection");
    hits=through;Choose(false);Command("hide",0,-1);
    assert(a.enabled&&!b.enabled);Command("restore",0,-1);
    auto edge=Trace(view,{2,50});assert(edge.empty());
    view.geometry.clear();unreadable=true;
    auto mixed=Trace(view,{25,50});
    assert(mixed.size()==1 && mixed[0].id==8 && view.uncertain && view.unknown[0].id==-5);
    b.enabled=false;Scan(-1);view.geometry.clear();
    assert(Trace(view,{25,50}).empty() && view.uncertain && view.unknown.size()==1);
    actorTarget=actorSource=-5;actorChoices="[[42,\"Rig\",3]]";
    alternatives=view.unknown;selected.clear();Publish();
    assert(State().find("\"actor\":-5,\"ink\":[100,0,0],\"actorSource\":-5,\"actorChoices\":[[42,\"Rig\",3]]")!=std::string::npos);
    auto rev=stateRevision*8;
    assert(State(rev)==R"({"unchanged":true})");
    Publish();assert(State(rev).size()==18);
    assert(State(rev,true).find("\"monitor\":true")!=std::string::npos);
    assert(State(rev,false,1).find("\"keyWarnings\":1")!=std::string::npos);
    assert(State(rev+3,true,1).size()==18);
    actorTarget=actorSource=0;actorChoices="[]";
    assert(State().find("\"candidate\":true")!=std::string::npos);
    Command("candidate",8,-1);assert(selected.empty());
    Command("candidate",-5,-1);assert(selected.contains(-5)&&a.enabled);
    Command("clear",0,-1);assert(alternatives.empty());b.enabled=true;Scan(-1);
    auto& g=Readback::api;
    for(auto ptr:{&g.vb,&g.ib,&g.data,&g.dispose,&g.count,&g.stride,&g.nv,&g.dim,&g.indexFmt,
        &g.sub,&g.num,&g.topology,&g.base,&g.start,&g.stream,&g.offset,&g.fmt}) *ptr=ptr;
    g.ready=true;view.geometry.clear();
    assert(Trace(view,{25,50}).at(0).id==8&&copies==0);
    view.explicitPick=true;view.geometry.clear();
    auto gpu=Trace(view,{25,50});
    assert(gpu.size()==2&&gpu[0].id==-5&&copies==2&&disposed==2);
    view.explicitPick=false;view.geometry.clear();
    assert(Trace(view,{25,50})[0].id==-5&&copies==2);
    assert(Trace(view,{50,50}).at(0).id==8);
    Readback::Clear();view.geometry.clear();copyFails=true;view.explicitPick=true;
    assert(Trace(view,{25,50}).at(0).id==8&&copies==3&&disposed==3);
    copyFails=false;g.ready=false;Readback::Clear();view.explicitPick=false;
    Readback::Layout layout{4,8,2,1,2,{{1,3,1}}};
    std::vector<uint8_t> vb(32),ib{0,0,0,0,1,0,2,0};
    vb[11]=0x3c; vb[21]=0xbc;
    Silhouette::Mesh decoded;
    assert(Readback::Decode(layout,vb,ib,decoded)&&decoded.vertices[1].x==1&&decoded.vertices[2].y==-1&&decoded.indices[2]==3);
    ib[6]=5;assert(!Readback::Decode(layout,vb,ib,decoded));
    ib[6]=2;vb[11]=0x7c;assert(!Readback::Decode(layout,vb,ib,decoded));
    puts("PASS simulated GraphicsBuffer read, reuse, release, failure, half vertices, base vertex, invalid indices");
    unreadable=false;view.geometry.clear();
    hits=Trace(view,{25,50});
    assert(hits.size()==2 && hits[0].id==-5 && hits[1].id==8);
    Choose(false); Command("toggle",0,-1);
    assert(!a.enabled && b.enabled && entities.at(-5).hidden);
    Publish();assert(State().find("\"id\":-5")!=std::string::npos);
    Command("one",-5,-1);assert(a.enabled);
    Command("next",0,-1);assert(selected==std::set<int>{8});
    Command("invert",0,-1);assert(selected==std::set<int>{-5});
    Command("solo",0,-1);assert(a.enabled && !b.enabled);
    Command("restore",0,-1);assert(a.enabled && b.enabled && !disabled.enabled);
    hits=Trace(view,{25,50});Picker::index=1;Choose(true);assert(selected.size()==2);
    for(unsigned flags=0;flags<32;flags++)
        assert(DeleteAllowed(flags&1,flags&2,flags&4,flags&8,flags&16)==(flags==17));
    Command("hide",0,-1);Command("hide",0,-1);
    assert(!a.enabled && !b.enabled && selected.size()==2);
    Command("savePaths",76,-1);assert(saveToken==76&&savedPaths.empty());
    entities.at(-5).type="SkinnedMeshRenderer";Command("savePaths",77,-1);assert(!savedPaths.empty());
    Command("undo",0,-1);assert(a.enabled&&b.enabled);
    Command("loadPaths:"+savedPaths,0,-1);assert(selected.size()==1&&selected.contains(-5)&&a.enabled);
    entities.at(-5).type="MeshRenderer";selected={8,-5};puts("PASS preset rejects ambiguous paths and only selects unique matches");
    Command("redo",0,-1);assert(!a.enabled&&!b.enabled);
    Command("restore",0,-1);assert(a.enabled && b.enabled && !disabled.enabled);
    puts("PASS Delete guard, repeated multi-hide, restore");
    selected={-5};Command("group",0,-1);assert(selected.size()==2);
    entities.at(-5).type="SkinnedMeshRenderer";
    pickFilter=2;auto staticOnly=Trace(view,{25,50});assert(staticOnly.size()==1&&staticOnly.front().id==8);
    pickFilter=1;Command("selectFiltered",0,-1);assert(selected==std::set<int>{-5});
    pickFilter=0;entities.at(-5).type="MeshRenderer";
    puts("PASS model group, static pick-through and skinned selection");
    selected={-5};Command("expand",2,-1);assert(selected.size()==1);
    Command("expand",1,-1);assert(selected.size()==2);
    Command("lock",0,-1);assert(selected.empty()&&Trace(view,{25,50}).empty());
    Command("unlockAll",0,-1);selected={8,-5};
    puts("PASS scoped selection, root refusal, locking, undo and redo");
    entities.at(8).blocked=true;
    Command("hide",0,-1);assert(!a.enabled && b.enabled);
    a.alive=false;arr.data[0]=&reused;assert(Scan(-1));
    assert(!selected.contains(-5) && !entities.at(-5).hidden && hits.empty());
    Command("undo",0,-1);assert(reused.enabled&&redo.empty());
    arr.header[3]=1;Scan(-1);assert(selected.empty());
    Command("solo",0,-1);assert(reused.enabled);
    // A hole must remain transparent, shared edges inside each strip must vanish.
    Silhouette::Buffer mask;assert(mask.resize(100,100));
    for(auto& f:view.geometry.at(-5).faces)mask.draw(f,-5);
    std::vector<uint32_t> pixels(10000);
    assert(mask.paint(pixels.data(),0,{-5}));
    assert(mask.ids[5050]==0 && mask.ids[5025]==-5);
    assert(pixels[5050]==0 && pixels[5025]==0 && pixels[5010]==0xff39f3da);
    assert(mask.paint(pixels.data(),-5,{}) && pixels[5010]==0xffffd265);
    for(auto& f:view.geometry.at(8).faces)mask.draw(f,8);
    assert(mask.ids[5050]==8 && mask.ids[5025]==-5);
    assert(mask.paint(pixels.data(),8,{-5}));
    // Non-square, offset viewport, clipped triangle, negative ID and moving model.
    Silhouette::Mesh mesh;
    mesh.vertices={{-.5f,-.5f,0},{.5f,-.5f,0},{0,.5f,0}};
    mesh.indices={0,1,2};mesh.model=identity();
    Silhouette::Viewport rect{100,50,400,200};
    auto test=[&](float x,float y){
        bool inside=false;
        Silhouette::Project(mesh,identity(),rect,[&](auto face){
            float z;inside|=Silhouette::Contains(face,x,y,z);
        });return inside;
    };
    assert(test(300,150)&&!test(430,150));
    mesh.model.a[12]=.65f;
    assert(!test(300,150)&&test(430,150));
    mesh.model.a[14]=-3;assert(!test(430,150));
    mesh.model=identity();mesh.vertices[0].z=-2;
    assert(test(300,150)&&!test(217,195));
    Silhouette::Viewport mapped{};
    Ray rr;
    mapped={0,0,1920,1080};
    assert(!FitLive(mapped,1920,1080,16.f/9,16.f/9,0));
    assert(FitLive(mapped,1920,1080,40.f/17,16.f/9,0));
    assert(std::abs(mapped.top-132)<.01&&std::abs(mapped.height-816)<.01);
    assert(!ClientRay(identity(),mapped,{800,110},rr));
    assert(ClientRay(identity(),mapped,{800,283},rr));
    assert(std::abs((1-rr.origin.y)*540-200.5)<.1);
    assert(!FitLive(mapped,1920,1080,40.f/17,40.f/17,0));
    mapped={0,0,1280,720};
    assert(FitLive(mapped,1280,720,16.f/9,16.f/9,1)&&std::abs(mapped.top-88)<.01);
    mapped={0,0,1280,720};
    assert(!FitLive(mapped,1280,720,40.f/17,40.f/17,2)&&mapped.top==0);
    puts("PASS Live 1920x816, 1280x544, letterbox reject, studio full frame");
    for(bool texture:{false,true}){
        for(bool known:{false,true}){
            assert(MapViewport(1920,1080,1920,1080,{0,0,3840,2160},{0,0,1,1},known,texture,mapped));
            assert(mapped.left==0&&mapped.top==0&&mapped.width==1920&&mapped.height==1080);
            assert(ClientRay(identity(),mapped,{700,650},rr));
            assert(std::abs((1+rr.origin.x)*960-700.5f)<.001f);
            assert(std::abs((1-rr.origin.y)*540-650.5f)<.001f);
        }
    }
    assert(MapViewport(1920,1080,2560,1440,{0,0,1280,720},{.25,.25,.5,.5},true,false,mapped));
    assert(mapped.left==480 && mapped.top==270 && mapped.width==960 && mapped.height==540);
    assert(!ClientRay(identity(),mapped,{479,300},rr));
    Silhouette::Matrix perspective{};
    perspective.a[0]=1.3f;perspective.a[5]=1.9f;perspective.a[10]=-1.002f;
    perspective.a[11]=-1;perspective.a[14]=-.2002f;perspective.a[8]=.17f;
    for(auto pt:{POINT{700,650},POINT{480,270},POINT{1439,809}}){
        assert(ClientRay(perspective,mapped,pt,rr));
        auto q=perspective.mul({rr.origin.x+rr.direction.x*4,rr.origin.y+rr.direction.y*4,rr.origin.z+rr.direction.z*4,1});
        assert(std::abs(mapped.left+(1+q.x/q.w)*480-pt.x-.5)<.001);
        assert(std::abs(mapped.top+(1-q.y/q.w)*270-pt.y-.5)<.001);
    }
    assert(!ClientRay({},mapped,{700,650},rr));
    puts("PASS 2x target, shifted viewport, perspective, ortho, client ray round trip");
    puts("PASS hole target + hide, overlapping depth, unknown alternatives, ID, restore, protection, moving viewport, edge alpha, clipping");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'core.cpp'
    path.write_text(mock+(base/'src/LiveNames.inl').read_text()+s+rpc+test)
    subprocess.run(['g++','-std=c++20','-O1','-fsanitize=undefined',path,'-o',path.with_suffix('')],check=True)
    subprocess.run([path.with_suffix('')],check=True)
