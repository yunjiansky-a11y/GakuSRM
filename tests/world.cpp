#include <bits/stdc++.h>
struct Vec3{float x,y,z;};
#include "../src/Silhouette.inl"
std::map<std::string,int> names;
void* tag(const std::string& s){return &names[s];}
struct Root {void* ptr;int id=7;Root(void* p):ptr(p){} void* get(){return ptr;}};
bool hidden=false,fail=false,active=false;
int parents=0,uploads=0,deleted=0,poses=0;
struct Fake{
    void *gameObjectClass=tag("go"),*setActive=tag("activate");
    void* methodFromName(void*,const char* n,int){return tag(n);}
    void* classFromName(void*,const char*,const char* n){return tag(n);}
    void* stringNew(const char* s){return tag(s);}
    void* typeObject(void* c){return c;}
    void* classType(void* c){return c;}
    bool arrayNew=true;
}g_api;
void *gameAssembly=tag("asm"),*coreModule=tag("core"),*baseModule=tag("base"),*layerMethod=tag("layer"),
 *destroy=tag("destroy"),*ownerMethod=tag("owner"),*g_getTransform=tag("transform"),*meshClass=tag("mesh"),
 *meshCtor=tag("ctor"),*transformMatrix=tag("localToWorld");
bool findById=true,aliveMethod=true;
void* allocate(void* c){return c;}
void* Exact(void*,void*,const char* n,std::initializer_list<const char*>){return tag(n);}
int GetId(void* p){return p==tag("original")?7:0;}
void Log(const char*,...){}
std::string lineInfo;
void Publish(){}
struct Entity{bool enabled=true,active=true;std::string type="SkinnedMeshRenderer";uint64_t generation=1;bool hidden=false,visible=true;Root root{tag("original")};};
std::map<int,Entity> entities{{7,{}}};
void Update(Entity& e,void*,int){e.visible=!hidden;}
bool RefreshPose(int,Silhouette::Mesh&,int,std::optional<Root>*){++poses;return !hidden;}
Silhouette::Matrix eye{};
struct View{
    bool canProject=true;
    int mask=-1;
    Silhouette::Matrix vp=eye;
    Silhouette::Viewport rect{0,0,1920,1080};
    bool Open(int){return true;}
};
void *projection=tag("proj"),*viewMatrix=tag("view"),*farMethod=tag("farClip"),*maskMethod=tag("mask"),*g_cameraMain=tag("original");
template<class T>bool Value(void*,void* m,T& out){
    if constexpr(std::is_same_v<T,Silhouette::Matrix>){out=eye;if(m==projection)out.a[10]=.001f;}
    else if constexpr(std::is_same_v<T,float>)out=100.f;
    else out=1;
    return true;
}
void* Invoke(void* o,void* method,void** a){
    if(method==ownerMethod)return tag("realGO");
    if(method==g_getTransform)return o==tag("realGO")?tag("parent"):tag("child");
    if(method==tag("AddComponent")){assert(o==tag("go"));return a[0];}
    return method;
}
namespace GameLine{
bool blocked=false;
void Fail(const char*){blocked=true;}
bool Call(void* obj,void* method,void** args=nullptr){
    assert(obj!=tag("original")&&obj!=tag("realGO")&&obj!=tag("parent"));
    if(method==tag("SetParent")){
        assert(obj==tag("child")&&args[0]==tag("parent")&&!*static_cast<bool*>(args[1]));parents++;
    }
    if(method==g_api.setActive){assert(obj==tag("go"));active=*static_cast<bool*>(args[0]);}
    if(method==destroy){
        assert(args[0]==tag("go")||args[0]==tag("mesh")||args[0]==tag("Material")||args[0]==tag("Texture2D"));deleted++;
    }
    return true;
}
bool One(void* obj,void* method,void* arg){void* args[]={arg};return Call(obj,method,args);}
template<class T>bool Upload(void* m,void*,void*,const std::vector<T>& data){
    assert((m==meshClass||m==tag("Texture2D"))&&!data.empty());++uploads;return !fail;
}
}
int lineWidth=33,pickRGB=0x39f3da,hoverRGB=0xffd265;std::set<int> selected{7};uint64_t clockMS=0;uint64_t GetTickCount64(){return clockMS;}
#include "../src/WorldOutline.inl"
bool backgroundOn=false;
namespace Studio {
bool Photo(const std::string&,int,int){backgroundOn=true;return true;}
bool RestoreBackground(){backgroundOn=false;return true;}
}
void Report(const std::string& s){lineInfo=s;}
#include "../src/Picture.inl"
struct Item{int id;bool picked;Silhouette::Mesh mesh;bool animated;};
struct Snapshot{int owner=1;std::vector<Item> items;};
int main(){
    for(int i=0;i<16;i+=5)eye.a[i]=1;
    Snapshot s{1,{{7,true,{eye,{{0,0,0},{0,1,0},{1,1,0}},{0,1,2}},false}}};
    WorldLine::Sync(s);assert(active&&parents==1&&uploads==2);
    WorldLine::Sync(s);assert(uploads==2);
    s.items[0].animated=true;
    for(int i=0;i<60;i++)WorldLine::Sync(s);
    assert(poses==60&&uploads==62&&parents==1);
    entities.at(7).hidden=true;WorldLine::Sync(s);
    assert(!active&&deleted==3&&WorldLine::parts.empty());
    entities.at(7).hidden=false;WorldLine::Sync(s);
    entities.clear();WorldLine::Sync(s);assert(!active&&deleted==6);
    entities.emplace(7,Entity{});fail=true;WorldLine::Sync(s);
    assert(!GameLine::blocked&&WorldLine::failed.contains(7)&&!active&&deleted==9&&WorldLine::parts.empty());
    fail=false;WorldLine::Sync(s);assert(!active);clockMS=2001;WorldLine::Sync(s);assert(active&&WorldLine::failed.empty());
    WorldLine::Release();
    Picture::Bind();
    auto img=[](int id){
        Picture::transfer.token=id;
        Picture::transfer.pixels.resize(Picture::width*Picture::height);
        Picture::Show(id);
    };
    auto d=deleted;img(1);
    assert(active&&backgroundOn&&Picture::active);
    auto u=uploads;Picture::Poll();assert(u==uploads);
    backgroundOn=false;Picture::Poll();assert(!Picture::active&&deleted==d+4);
    fail=true;img(2);assert(!Picture::active&&!backgroundOn&&deleted==d+8);
    puts("PASS picture quad creation, cached projection, texture release and upload failure rollback");
    puts("PASS local parenting, 60 skin updates, static reuse, hide, destroyed source, failure teardown; original untouched");
}
