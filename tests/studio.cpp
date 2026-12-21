#include <bits/stdc++.h>
uint64_t GetTickCount64(){static uint64_t now=0;return now+=300;}
struct Vec3{float x,y,z;};
struct Node{
    int id;
    std::string name;
    Node* parent=nullptr;
    bool alive=true;
};
Node cam{100,"camera"},other{101,"other"},prop{2,"mdl_prp_drum"},actor{3,"mdl_chr_one"},
     drum{-5,"drum",&prop},hair{6,"hair",&actor},sky{7,"stage"};
Node* mainCamera=&cam;
struct Root{
    Node* p;
    Root(void* v):p((Node*)v){}
    void* get(bool* uncertain=nullptr)const{if(uncertain)*uncertain=false;return p->alive?p:nullptr;}
};
struct Entity{
    Root root;
    std::string type="MeshRenderer";
    bool locked=false,blocked=false,visible=true,enabled=true,hidden=false;
    uint64_t generation=1;bool autoHidden=false,privateCopy=false;bool active=true;std::string name="Geo_chair1",parent="furniture",label;
};
std::map<int,Entity> entities{{-5,{&drum}},{6,{&hair,"SkinnedMeshRenderer"}},{7,{&sky}}};
std::set<int> selected{-5};
bool Change(Entity& e,bool show,int,bool scenery=false){
    if(!show&&(e.locked||(e.blocked&&!scenery)))return false;
    e.autoHidden=false;
    e.enabled=e.visible=show;e.hidden=!show;return true;
}
int GroupKey(Entity& e,bool){auto p=e.root.p->parent;return p?p->id:0;}
void ForgetCandidates(){}
int hover=0,painted=0,propCount=0;
std::atomic<bool> g_ignoreProtection=false;void* layerMethod=nullptr;
bool backgroundOn=false,findById=true,aliveMethod=true,batched=false;
int children=0,flags=1;
Vec3 vectors[]={{0,0,0},{0,0,0},{1,1,1}};
float rgba[]={.2f,.3f,.4f,1};
bool rejectFlags=false;
std::string msg,propState;
void Log(const char*,...){}
void Report(std::string s){msg=s;}
void Publish(){}
std::map<std::string,int> tags;
void* tag(std::string s){return &tags[s];}
void *g_cameraMain=tag("cam"),*g_parent=tag("parent"),*g_getTransform=tag("tr"),
     *ownerMethod=tag("owner"),*g_childCount=tag("count"),*staticBatch=tag("static");
int GetId(void* p){return p?static_cast<Node*>(p)->id:0;}
std::string GetName(void* p){return static_cast<Node*>(p)->name;}
Node cloneNode{93,"GakuSRM.Copy_1"};
Vec3 cloned[3]{};
bool failMaterial=false,mismatch=false,missingBatchValue=false,singleSet=false;
int meshCount=1;
void *rendererMatrix=tag("rendererMatrix"),*transformMatrix=tag("transformMatrix");
Node originalMat{223,"source"},privateMat{224,"instance"},externalMat{225,"external"};
void* activeMat=&originalMat;
bool readFailure=false,ignoreDetach=false,failAfterAttach=false,refuseRestore=false;
void* cloneMaterial=nullptr;
Node* mockBone=nullptr;Node* secondBone=nullptr;
void* Invoke(void* p,void* m,void**,bool* succeeded=nullptr){
    if(succeeded)*succeeded=true;
    if(m==tag("bones"))return secondBone&&GetId(p)==203?secondBone:mockBone;
    if(m==tag("get_sharedMaterial")){
        if(readFailure){if(succeeded)*succeeded=false;return nullptr;}
        return p==&cloneNode?cloneMaterial:activeMat;
    }
    if(m==tag("Find"))return tag("shader");

    if(m==tag("component")||m==tag("mesh")||m==tag("mats")||m==tag("shared"))return p;
    if(m==g_cameraMain)return mainCamera;
    if(m==g_parent)return static_cast<Node*>(p)->parent;
    if(m==g_getTransform||m==ownerMethod)return p;
    return nullptr;
}
template<class T>bool Value(void*,void*,T&);
namespace GameLine{bool One(void*,void*,void*);}
#include "../src/EditHistory.inl"
#include "../src/PhotoStudio.inl"
std::string savedPaths;
int saveToken=0;
std::string PathKey(Entity& e,std::unordered_map<int,std::string>&){
    return e.root.p==&hair?"7777":e.root.p==&drum?"6162":e.root.p==&sky?"6364":"6566";
}
#include "../src/Silhouette.inl"
bool worldSpace=false;
float steps[3]{};
std::string treeJson;
std::string JsonEscape(const std::string& s){return s;}
void* coreModule=tag("core"),*gameAssembly=tag("assembly");
void* Exact(void*,void*,const char* n,std::initializer_list<const char*>){return tag(n);}
struct FakeApi {
    void* classFromName(void*,const char*,const char* n){return tag(n);}
    void* methodFromName(void*,const char* n,int){return tag(n);}
    void *setActive=tag("setActive"),*gameObjectClass=tag("gameObject");
    static void* stringNew(const char*){return tag("string");}
    static int arrayLength(void*){return 2;}
} g_api;
void *destroy=tag("destroy"),*componentMethod=tag("component"),*filterType=tag("filter"),
     *meshMethod=tag("mesh");
void* allocate(void* type){if(type==tag("Material")){privateMat.alive=true;return &privateMat;}cloneNode.alive=true;++cloneNode.id;return &cloneNode;}
void Update(Entity& e,void*,int){e.active=e.enabled=true;}
namespace WorldLine {
    struct A {
        void *ctor=tag("ctor"),*add=tag("add"),*parent=tag("setParent"),*layer=tag("layer"),
             *filter=tag("filter"),*renderer=tag("renderer"),*meshSet=tag("meshSet"),*materialSet=tag("singleSet");
    } api;
    bool bound=true;
    void Bind(){}
    void* Add(void* p,void*){return p;}
}
namespace GameLine {
    bool Call(void* obj,void* m,void** a){
        if(m==tag("SetColor")){assert(obj==&privateMat);return true;}
        assert(m==WorldLine::api.parent);
        static_cast<Node*>(obj)->parent=static_cast<Node*>(a[0]);return true;
    }
}
template<class T>bool Value(void*,void* m,T& out,void**){out=m==tag("HasProperty");return true;}
#include "../src/Surface.inl"
#include "../src/Copies.inl"
#include "../src/Arrange.inl"
Node guest{401,"mdl_chr_guest"};Vec3 guestValues[3]={{},{},{1,1,1}};int handleMode=0,heldActors=0;bool actorRelative=false,actorHold=true;int actorTarget=0,actorSource=0;std::string actorChoices="[]";void* rootBone=nullptr;
#include "../src/Actors.inl"
#include "../src/PictureData.inl"
#include "../src/Layout.inl"
namespace Ink {
struct E{int percent;bool automatic;};std::map<int,E> edits;
int Count(E&){return 1;}
bool Clear(int id){edits.erase(id);return true;}
void Command(int,std::string){}
}
struct Bounds{Vec3 center,extents;};void* boundsMethod=tag("bounds");
std::string& status=msg;
#include "../src/SceneProject.inl"
#include "../src/HandleMath.inl"
template<class T>bool Value(void* obj,void* m,T& out){
    if constexpr(std::is_same_v<T,Bounds>){out={{obj==&cloneNode?1.f:0.f,2,0},{0,1,0}};}
    if constexpr(std::is_same_v<T,Silhouette::Matrix>){out.a[12]=mismatch&&m==rendererMatrix?10:0;out.a[1]=-2;out.a[4]=1;out.a[10]=1;}
    using namespace Studio;
    if constexpr(std::is_same_v<T,int>)out=m==api.flags?flags:m==Copies::subMeshes?meshCount:children;
    if constexpr(std::is_same_v<T,bool>){if(m==staticBatch&&missingBatchValue)return false;out=m==tag("get_isSupported")||batched;}
    if constexpr(std::is_same_v<T,Color>)memcpy(&out,rgba,sizeof(out));
    if constexpr(std::is_same_v<T,Vec3>)for(int i=0;i<3;i++)if(m==api.read[i])out=obj==&guest?guestValues[i]:obj==&cloneNode?cloned[i]:vectors[i];
    return true;
}
bool GameLine::One(void* o,void* m,void* v){
    using namespace Studio;
    if(m==destroy&&v==&privateMat){privateMat.alive=false;return true;}
    if(m==tag("set_sharedMaterial")){
        if(o==&cloneNode){if(!ignoreDetach)cloneMaterial=v;return true;}
        if(refuseRestore&&v==&originalMat)return false;
        activeMat=v;
        if(failAfterAttach&&v==&privateMat)readFailure=true;
        return true;
    }
    if(m==Copies::setMaterials&&!failMaterial)cloneMaterial=activeMat;
    if(o==&privateMat)return true;
    if(m==destroy){assert(v==&cloneNode);cloneNode.alive=false;return true;}
    if(m==WorldLine::api.materialSet)singleSet=true;
    if(m==Copies::setMaterials&&failMaterial)return false;
    assert(o==&cam||o==&drum||o==&cloneNode||o==&actor||o==&guest);
    if(m==api.setFlags){if(rejectFlags)return false;flags=*static_cast<int*>(v);}
    if(m==api.setColor)memcpy(rgba,v,sizeof(rgba));
    for(int i=0;i<3;i++)if(m==api.write[i])(o==&guest?guestValues[i]:o==&cloneNode?cloned[i]:vectors[i])=*static_cast<Vec3*>(v);
    return true;
}
int main(){
    using namespace Studio;
    api.flags=tag("flags");api.color=tag("color");api.setFlags=tag("setFlags");api.setColor=tag("setColor");
    for(int i=0;i<3;i++){api.read[i]=tag("get"+std::to_string(i));api.write[i]=tag("set"+std::to_string(i));}
    replayTransform=ReplayTransform;
    Silhouette::Matrix eye{};for(int i:{0,5,10,15})eye.a[i]=1;
    Handles::Frame f;
    auto matrix=eye;matrix.a[12]=.25f;
    assert(Handles::ProjectAxes(eye,matrix,eye,{0,132,1920,816},f));
    assert(f.x==1200&&f.y==540&&Handles::HitAxis(f,1260,540)==0);
    assert(Handles::HitAxis(f,1200,470)==1&&Handles::HitAxis(f,1200,540)==-1);
    assert(Handles::Delta(f.axes[0],96,0,0,false)==.1f);
    assert(Handles::Delta(f.axes[1],0,-40,1,true)==2.f);
    assert(Handles::Delta(f.axes[0],50,0,2,false)==.5f);
    matrix.a[14]=2;assert(!Handles::ProjectAxes(eye,matrix,eye,{0,0,100,100},f));
    puts("PASS projected pivot, letterbox, hit regions, moves, rotations, scale, behind clipping");
    Surface::Bind();
    for(auto tag:{"T","S"}){
        auto valid=[&](const std::string& spec){
            int bg=-1;std::map<std::string,LayoutItem> rows;
            return ParseLayout(std::string("L1;-1;ab:")+tag+","+spec+";",bg,rows);
        };
        assert(valid("16777215,100,0,800,"));
        assert(!valid("16777216,100,0,800,")&&!valid("1,101,0,0,"));
        assert(!valid("1,100,-1,0,")&&!valid("1,100,0,801,"));
    }
    Surface::Command("tint:112233,50,778899,200,",-5);
    assert(activeMat==&privateMat&&Surface::Encode(-5)=="T,112233,50,778899,200,");
    readFailure=true;
    assert(!Surface::Reset(-5));
    assert(privateMat.alive&&activeMat==&privateMat&&Surface::changes.contains(-5));
    readFailure=false;
    SaveLayout(54);auto tintLayout=savedPaths;
    assert(Surface::Reset(-5)&&activeMat==&originalMat&&!privateMat.alive);
    LoadLayout(tintLayout,-1);assert(activeMat==&privateMat);
    assert(msg.find("布局已更改 1 项")!=std::string::npos);
    activeMat=&externalMat;assert(Surface::Reset(0)&&activeMat==&externalMat&&originalMat.alive);
    activeMat=&originalMat;
    Surface::Command("tint:S,112233,100,778899,0,",-5);
    assert(activeMat==&privateMat&&Surface::Encode(-5)=="S,112233,100,778899,0,");
    assert(Surface::Reset(-5)&&activeMat==&originalMat);
    Surface::Command("tint:S,112233,100,778899,0,",-5);SaveLayout(56);auto solidLayout=savedPaths;
    Surface::Reset(-5);LoadLayout(solidLayout,-1);assert(Surface::Encode(-5)=="S,112233,100,778899,0,");
    Surface::Reset(-5);
    Node body{203,"Geo_Body",&actor},second{204,"Geo_Body",&actor},stage{205,"PhotographyScene"};
    auto oldHair=hair.name;hair.name="Geo_Hair";actor.parent=&stage;
    entities.emplace(203,Entity{&body,"SkinnedMeshRenderer"});selected={6};
    Actors::Arm(6);assert(Actors::Current()==&actor);
    Actors::Move("pose:00+",6);assert(vectors[0].x==.05f);
    Actors::Move("pose:20+",6);assert(vectors[2].x==1.05f&&vectors[2].z==1.05f);
    Project::Parts();assert(Project::members.size()==2);
    Project::Toggle(203,false,-1);assert(entities.at(203).hidden);
    Project::Toggle(203,true,-1);assert(!entities.at(203).hidden);
    Project::Save(7,false);auto project=savedPaths;assert(project.starts_with("P1;7777:"));
    Actors::Reset(false);assert(vectors[0].x==0&&vectors[2].x==1&&!actorTarget);
    Project::Load(project+"bad",-1);assert(vectors[2].x==1);
    Project::Load(project,-1);assert(vectors[2].x==1.05f&&vectors[0].x==.05f);
    Project::Load(project,-1);assert(vectors[2].x==1.05f);
    Actors::Reset(true);
    puts("PASS project round trip, non-compounding scale, invalid input, part hide and restore");
    actor.parent=nullptr;Actors::Arm(6);assert(Actors::Current()==&actor);
    Actors::Move("pose:00+",6);Actors::Reset(false);assert(vectors[0].x==0);
    // Photography: four renderers, three skins, two roots in a single controller.
    {
        Node rb{301,"Root_Body",&actor},rh{302,"Root_Hair",&actor},rf{303,"Root_Face",&actor};
        Node face{304,"VLSkinningRenderer",&rf},extra{305,"Geo_HairProp",&rh};
        Node bodyBone{306,"Spine",&rb},hairBone{307,"Head",&rb};
        actor.name="hkne | CampusActorController[0]";
        body.parent=&rb;hair.parent=&rh;
        entities.emplace(304,Entity{&face,"MeshRenderer"});
        entities.emplace(305,Entity{&extra,"SkinnedMeshRenderer"});
        rootBone=tag("bones");mockBone=&hairBone;secondBone=&bodyBone;
        for(int pick:{203,6,304}){
            selected={pick};Actors::Arm(pick);
            if(Actors::Current()!=&actor)std::cerr<<msg<<"\n";
            assert(Actors::Current()==&actor&&actorTarget==pick);
            Actors::Move("pose:00+",pick);assert(vectors[0].x==.05f);
            Actors::Reset(false);assert(vectors[0].x==0);
        }
        selected={6};Actors::Arm(6);assert(Actors::Current()==&actor);Actors::Move("pose:00+",6);
        for(int frame=1;frame<=60;++frame){
            vectors[0]={frame*.01f,float(frame),3};
            Actors::Poll();Actors::Maintain();
            assert(actorTarget==6&&std::abs(vectors[0].x-.05f)<.0001f&&vectors[0].y==frame);
        }
        Actors::Move("pose:00+",6);assert(vectors[0].x==.1f);
        assert(Actors::Write(0,{.4f,0,0},{.1f,0,0}));
        assert(vectors[0].x==.4f&&vectors[0].y==60);
        unsigned held=Actors::HeldAxes(0);
        Vec3 dragStart=vectors[0];
        assert(Actors::Write(0,{.4f,80,3},dragStart));
        vectors[0].y=70;Actors::Poll();assert(vectors[0].y==80);
        assert(Actors::CancelDrag(0,dragStart,held));
        assert(Actors::HeldAxes(0)==1&&vectors[0].y==70);
        vectors[0].z=8;
        Actors::Reset(false);
        assert(std::abs(vectors[0].x-.6f)<.0001f&&vectors[0].y==70&&vectors[0].z==8);
        Actors::Arm(6);Actors::Move("pose:11+",6);Actors::Move("pose:20+",6);
        vectors[1]={12,0,15};vectors[2]={1,1,1};Actors::Maintain();
        assert(vectors[1].x==12&&vectors[1].y==5&&vectors[1].z==15&&vectors[2].x==1.05f);
        Actors::Configure(false,false);vectors[1].y=30;Actors::Poll();assert(vectors[1].y==30&&actorTarget==6);
        Actors::Reset(false);assert(vectors[1].y==30);
        actorHold=true;vectors[0]={};vectors[1]={};
        puts("PASS 60 animated frames, stable edited axes, panel + handle, release and restore");
        selected={203};Actors::Arm(203);
        Actors::Configure(true,true);
        vectors[2]={1,2,.5f};
        Actors::Move("pose:00+",203);Actors::Move("pose:11+",203);Actors::Move("pose:20+",203);
        assert(vectors[2].x==1.05f&&vectors[2].y==2.1f&&vectors[2].z==.525f);
        assert(heldActors==1);handleMode=1;Actors::Disarm();selected.clear();
        assert(handleMode==0&&!actorTarget&&Actors::Holding());
        for(int i=1;i<=60;i++){
            vectors[0]={float(i),2,3};vectors[1].y=float(i*2);
            vectors[2]={2,4,1};
            Actors::Poll();Actors::Maintain();
            assert(std::abs(vectors[0].x-i-.05f)<.0001f&&vectors[1].y==i*2+5);
            assert(vectors[2].x==2.1f&&vectors[2].y==4.2f&&vectors[2].z==1.05f);
        }
        selected={304};Actors::Arm(304);assert(actorRelative&&heldActors==1);
        Node guestBody{402,"Geo_Body",&guest},guestHair{403,"Geo_Hair",&guest};
        entities.emplace(402,Entity{&guestBody,"SkinnedMeshRenderer"});
        entities.emplace(403,Entity{&guestHair,"SkinnedMeshRenderer"});
        selected={402};rootBone=nullptr;Actors::Arm(402);
        assert(!actorRelative&&Actors::Current()==&guest);
        Actors::Move("pose:00+",402);Actors::Disarm();assert(heldActors==2);
        vectors[0].x=9;guestValues[0].x=8;Actors::Maintain();
        assert(std::abs(vectors[0].x-9.05f)<.0001f&&guestValues[0].x==.05f);
        selected={403};Actors::Arm(403);Actors::Reset(false);
        assert(heldActors==1&&guestValues[0].x==8);
        Actors::Reset(true);assert(!heldActors&&vectors[0].x==9&&vectors[2].y==4);
        selected={402};Actors::Arm(402);Actors::Move("pose:00+",402);Actors::Disarm();
        ++entities.at(402).generation;guestValues[0].x=22;
        Actors::Poll();Actors::Poll();Actors::Poll();assert(guestValues[0].x==22&&!heldActors);
        entities.erase(402);entities.erase(403);rootBone=tag("bones");
        vectors[0]={};vectors[1]={};vectors[2]={1,1,1};
        puts("PASS multi-actor selection, relative pose, uniform ratio, independent restore and ID reuse");
        selected={203};Actors::Arm(203);
        vectors[1]={0,0,180};vectors[2]={1,2,.5f};
        Actors::Move("pose:20+",203);Actors::Disarm();
        for(int frame=0;frame<60;++frame){
            vectors[2]={1,2,.5f};
            Actors::Maintain(&guest);assert(vectors[2].x==1);
            Actors::Maintain(&actor);
            assert(vectors[1].z==180&&vectors[2].x==1.05f&&vectors[2].y==2.1f&&vectors[2].z==.525f);
            // Known local markers under a 180-degree roll. All world deltas
            // from the common pivot must scale by one factor.
            for(Vec3 local: {Vec3{.25f,.8f,.05f},Vec3{.1f,1.55f,.15f},Vec3{.2f,1.6f,-.1f}}){
                Vec3 original{-local.x,-2*local.y,.5f*local.z};
                Vec3 scaled{-vectors[2].x*local.x,-vectors[2].y*local.y,vectors[2].z*local.z};
                for(int i=0;i<3;++i)assert(std::abs(Component(scaled,i)-1.05f*Component(original,i))<.00001f);
            }
        }
        Actors::Reset(true);vectors[1]={};vectors[2]={1,1,1};
        puts("PASS 180 degree roll, nonuniform base scale, early actor isolation and marker ratios");
        actor.name="ttmr | CampusActorController[3]";
        Node bag{501,"Root_Bag",&actor},strap{502,"Geo_Strap",&bag};
        entities.emplace(502,Entity{&strap,"MeshRenderer"});
        selected={203};Actors::Arm(203);
        assert(Actors::Current()==&actor&&msg.find("5 个部件")!=std::string::npos);Actors::Reset(false);
        bag.name="sub | CampusActorController[4]";Actors::Arm(203);assert(!actorTarget);
        bag.name="Root_Bag";entities.at(502).locked=true;Actors::Arm(203);assert(!actorTarget);
        entities.at(502).locked=false;entities.at(502).type="SkinnedMeshRenderer";
        Actors::Arm(203);assert(Actors::Current()==&actor);Actors::Reset(false);
        entities.erase(502);
        puts("PASS five-part controller, static and shared-bone accessories, nested actor and locked branch");
        selected={304};actor.name="other | CampusActorController[12]";
        Actors::Arm(304);assert(Actors::Current()==&actor);Actors::Reset(false);
        hairBone.parent=&stage;Actors::Arm(304);assert(!actorTarget);hairBone.parent=&rb;
        entities.at(305).locked=true;Actors::Arm(304);assert(!actorTarget);entities.at(305).locked=false;
        extra.parent=&actor;Actors::Arm(304);assert(!actorTarget);extra.parent=&rh;
        entities.emplace(204,Entity{&second,"SkinnedMeshRenderer"});
        Actors::Arm(304);assert(!actorTarget);entities.erase(204);
        actor.name="other | CampusActorController[bad]";Actors::Arm(304);assert(!actorTarget);
        body.parent=hair.parent=&actor;selected={6};
        entities.erase(304);entities.erase(305);rootBone=nullptr;mockBone=secondBone=nullptr;
        puts("PASS CampusActorController: body, hair, face, two bone roots, restore and rejection guards");
    }
    actor.name="Rig";Actors::Arm(6);assert(!actorTarget&&actorChoices!="[]");
    Actors::Arm(6,actor.id);assert(Actors::Current()==&actor);Actors::Reset(false);
    entities.at(203).locked=true;Actors::Arm(6,actor.id);
    assert(!actorTarget&&msg.find("锁定")!=std::string::npos);
    entities.at(203).locked=false;
    actor.name="IdolRuntime(Clone)";
    Actors::Arm(6);assert(!actorTarget&&actorChoices!="[]");
    Actors::Arm(6,actor.id);assert(Actors::Current()==&actor);Actors::Reset(false);
    body.name=hair.name="VLSkinningRenderer";
    Actors::Arm(6);assert(!actorTarget&&actorChoices=="[]"&&msg.find("IdolRuntime(Clone)")!=std::string::npos);
    Node pelvis{207,"J_Bip_C_Hips",&actor},otherRig{208,"J_Hips",&actor};
    rootBone=tag("bones");mockBone=&pelvis;
    Actors::Arm(6);assert(!actorTarget&&actorChoices!="[]");
    Actors::Arm(6,actor.id);assert(Actors::Current()==&actor);Actors::Reset(false);
    secondBone=&otherRig;Actors::Arm(6,actor.id);assert(!actorTarget&&actorChoices=="[]");
    secondBone=nullptr;entities.at(203).active=false;
    Actors::Arm(6);assert(!actorTarget&&actorChoices!="[]");
    Actors::Arm(6,actor.id);assert(Actors::Current()==&actor);Actors::Reset(false);
    pelvis.parent=&stage;Actors::Arm(6,actor.id);assert(!actorTarget&&actorChoices=="[]");
    entities.at(203).active=true;rootBone=nullptr;mockBone=nullptr;
    actor.parent=&stage;actor.name="rig";body.name=hair.name="VLSkinningRenderer";
    Actors::Arm(6);assert(!actorTarget&&actorChoices!="[]");
    Actors::Arm(6,actor.id);assert(Actors::Current()==&actor);Actors::Reset(false);
    actor.name="mdl_chr_one";body.name="Geo_Body";hair.name="Geo_Hair";
    entities.emplace(204,Entity{&second,"SkinnedMeshRenderer"});
    Actors::Arm(6);assert(!actorTarget);
    entities.erase(203);entities.erase(204);selected={-5};hair.name=oldHair;actor.parent=nullptr;
    Picture::Transfer packet;std::vector<uint32_t> bytes;
    assert(!packet.Append(1,0,"QQQQQQ")&&!packet.Append(5,1,"000000"));
    std::string chunk;for(int i=0;i<8192;i++)chunk+="ff0080";
    for(int i=0;i<1280*720;i+=8192)assert(packet.Append(8,i,chunk.substr(0,6*std::min(8192,1280*720-i))));
    assert(!packet.Take(9,bytes)&&packet.Take(8,bytes)&&bytes.size()==1280*720&&bytes.back()==0xff8000ff);
    puts("PASS material isolation, layout, external override, actor root and ambiguity, image chunks");
    Copies::materials=tag("mats");Copies::setMaterials=tag("setMats");
    Surface::Command("tint:S,100,100,0,0,",-5);
    assert(activeMat==&privateMat);
    ignoreDetach=true;Copies::Duplicate(-5,-1);
    assert(Copies::owned.empty()&&!cloneNode.alive&&privateMat.alive);
    assert(Copies::lastFailure.find("分离")!=std::string::npos);
    ignoreDetach=false;assert(Surface::Reset(-5));
    failAfterAttach=refuseRestore=true;
    assert(!Surface::Apply(-5,{.solid=true}));
    assert(activeMat==&privateMat&&privateMat.alive);
    failAfterAttach=readFailure=refuseRestore=false;
    assert(Surface::Reset(-5)&&activeMat==&originalMat&&!privateMat.alive);
    puts("PASS transient read, ignored clone setter, failed write verification and restoration");
    failMaterial=true;Copies::Duplicate(-5,-1);assert(Copies::owned.empty()&&!cloneNode.alive);
    failMaterial=false;batched=true;Copies::Duplicate(-5,-1);assert(Copies::owned.empty());batched=false;
    staticBatch=nullptr;
    prop.name="mdl_env_cmn-parts_furniture-photobooth-04_tire0 Variant (3)";
    auto& tire=entities.at(-5);
    tire.name=drum.name="Geo_tire0";tire.parent=prop.name;
    mismatch=true;Copies::Duplicate(-5,-1);
    assert(Copies::owned.empty()&&msg.find("矩阵")!=std::string::npos);mismatch=false;
    drum.name="Combined Mesh (root)";Copies::Duplicate(-5,-1);assert(Copies::owned.empty());
    drum.name="Geo_tire0";tire.name="unknown";Copies::Duplicate(-5,-1);assert(Copies::owned.empty());
    tire.name=drum.name;
    Copies::shared=tag("shared");Copies::subMeshes=tag("subMeshes");Copies::materials=nullptr;
    meshCount=2;Copies::Duplicate(-5,-1);assert(Copies::owned.empty()&&!singleSet);
    meshCount=1;Copies::Duplicate(-5,-1);int copyId=cloneNode.id;
    assert(singleSet&&entities.at(copyId).privateCopy);
    Copies::materials=tag("mats");
    puts("PASS missing batch getter: Geo_tire0, single material fallback, combined mesh and mismatched matrices");
    assert(Copies::owned.size()==1&&selected.contains(copyId)&&cloned[0].x==.25f);
    assert(vectors[0].x==0&&cloneNode.parent==&prop);
    Arrange::Tree();Arrange::Select(prop.id);assert(selected.size()==2&&selected.contains(-5));
    auto ids=std::string("multi:00:-5,")+std::to_string(copyId)+",";
    Arrange::Begin(ids,121);Arrange::Delta("delta:0.1",121);Arrange::Delta("delta:0.5",121);Arrange::Finish();
    assert(vectors[0].x==.5f&&cloned[0].x==.75f&&undo.back().size()==2);
    Replay(true,-1);assert(vectors[0].x==0&&cloned[0].x==.25f);
    steps[0]=.25f;assert(Arrange::Snap(.37f,0)==.25f);
    Arrange::inverse=tag("inv");worldSpace=true;
    auto suffix=std::string(":-5,")+std::to_string(copyId)+",";
    Project::Place("place:1:0"+suffix);assert(vectors[0].x==-1&&cloned[0].x==-.75f);
    Replay(true,-1);assert(vectors[0].x==0&&cloned[0].x==.25f);
    Project::Place("place:0:2"+suffix);assert(cloned[0].y==-2);
    Replay(true,-1);assert(cloned[0].y==0);
    puts("PASS world floor, row spacing and batch undo");
    Arrange::Nudge("nudge00+");
    assert(vectors[0].y==-.5f&&cloned[0].y==-.5f&&undo.back().size()==2);
    Replay(true,-1);assert(vectors[0].y==0&&cloned[0].y==0);
    Replay(false,-1);assert(vectors[0].y==-.5f&&cloned[0].y==-.5f);
    ResetProps(0);worldSpace=false;steps[0]=0;
    selected={copyId};Adjust("prop11=30",copyId);
    SaveLayout(88);auto layout=savedPaths;assert(layout.find("C")!=std::string::npos);
    Copies::Remove(copyId);assert(!cloneNode.alive&&drum.alive);
    staticBatch=tag("static");missingBatchValue=true;
    LoadLayout(layout,-1);assert(Copies::owned.size()==1&&cloned[1].y==30&&cloneNode.id!=copyId);
    LoadLayout(layout,-1);assert(Copies::owned.size()==1);
    drum.alive=false;Copies::Prune();assert(Copies::owned.empty()&&!cloneNode.alive&&!entities.contains(cloneNode.id));
    missingBatchValue=false;
    prop.name="mdl_prp_drum";drum.name="drum";tire.name="Geo_chair1";tire.parent="furniture";
    drum.alive=true;entities.erase(cloneNode.id);selected={-5};undo.clear();redo.clear();
    puts("PASS clone rollback, hierarchy, two-object world delta, grouped undo, snap, copy rebuild, reuse and source loss");
    gesture=++sequence;
    for(int i=1;i<=80;i++)assert(Adjust("prop00="+std::to_string(i),-5));
    gesture=0;assert(undo.size()==1&&vectors[0].x==80);
    Replay(true,-1);assert(vectors[0].x==0&&redo.size()==1);
    Replay(false,-1);assert(vectors[0].x==80);
    assert(Adjust("prop11=33.5",-5));assert(Adjust("prop22=2.5",-5));
    Change(entities.at(7),false,-1);
    SaveLayout(102);assert(saveToken==102&&savedPaths.starts_with("L1;-1;"));
    ResetProps(0);Change(entities.at(7),true,-1);
    assert(undo.empty());assert(savedPaths.find("6162:V,")!=std::string::npos);
    Change(entities.at(-5),false,-1);LoadLayout(savedPaths,-1);
    assert(entities.at(-5).enabled);
    assert(vectors[0].x==80&&vectors[1].y==33.5f&&vectors[2].z==2.5f&&entities.at(7).hidden);
    assert(undo.size()==1&&undo.back().size()==5);
    Replay(true,-1);assert(vectors[0].x==0&&vectors[1].y==0&&vectors[2].z==1&&!entities.at(7).hidden);
    Replay(false,-1);assert(vectors[0].x==80&&entities.at(7).hidden);
    vectors[0].x=13;Replay(true,-1);assert(vectors[0].x==13);
    ResetProps(0);Change(entities.at(-5),true,-1);vectors[0].x=0;undo.clear();redo.clear();
    LoadLayout("L1;-1;6364:H,;6162:0,1,nan,3,;",-1);assert(!entities.at(7).hidden);
    entities.at(-5).locked=true;LoadLayout("L1;-1;6162:0,1,2,3,;",-1);assert(vectors[0].x==0);
    entities.at(-5).locked=false;
    entities.emplace(33,Entity{&drum});LoadLayout("L1;-1;6162:0,1,2,3,;",-1);
    assert(vectors[0].x==0);entities.erase(33);
    LoadLayout("L1;65280;",-1);assert(backgroundOn&&rgba[1]==1);SaveLayout(103);
    assert(savedPaths=="L1;65280;");RestoreBackground();
    puts("PASS 80 updates grouped, mixed history, external edit, layout round trip, invalid data, locks, duplicate path and chroma");
    SetBackground(0x00ff00);assert(flags==2&&rgba[1]==1&&backgroundOn);
    SetBackground(0x0000ff);assert(rgba[2]==1);
    mainCamera=&other;Poll();assert(!backgroundOn&&flags==1&&rgba[0]==.2f);
    mainCamera=&cam;rejectFlags=true;SetBackground(0);assert(!backgroundOn&&rgba[0]==.2f);
    rejectFlags=false;SetBackground(0);rgba[2]=.8f;Poll();assert(backgroundOn&&flags==2&&rgba[2]==0);RestoreBackground();assert(flags==1&&rgba[2]==.4f);
    SetBackground(0);cam.alive=false;Poll();assert(!backgroundOn);
    puts("PASS background restore, failed setter rollback, camera switch, external override, object loss");
    cam.alive=true;flags=1;rgba[0]=.2f;rgba[1]=.3f;rgba[2]=.4f;
    Adjust("prop00=-1.234567",-5);SyncValues();assert(vectors[0].x==-1.234567f&&propState.find("-1.234567")!=std::string::npos);
    Adjust("prop00=nan",-5);Adjust("prop00=1x",-5);Adjust("prop22=0",-5);
    assert(vectors[0].x==-1.234567f&&vectors[2].z==1);
    Adjust("prop11=22.25",-5);Adjust("prop22=0.8125",-5);
    assert(vectors[1].y==22.25f&&vectors[2].z==.8125f);
    ResetProps(0);assert(vectors[0].x==0&&vectors[2].z==1);
    Adjust("prop00+",-5);Adjust("prop11-",-5);Adjust("prop22+",-5);
    assert(vectors[0].x==.05f&&vectors[1].y==-5&&vectors[2].z==1.05f&&propCount==1);
    vectors[0].x=8;ResetProps(-5);assert(vectors[0].x==8&&vectors[1].y==0&&vectors[2].z==1&&!propCount);
    batched=true;Adjust("prop00+",-5);batched=false;children=2;Adjust("prop00+",-5);
    children=0;Adjust("prop00+",6);assert(!propCount&&vectors[0].x==8);
    Adjust("prop00+",-5);drum.alive=false;Poll();assert(!propCount&&vectors[0].x>8);drum.alive=true;
    puts("PASS prop XYZ, field ownership, batching, parent guard, wrong selection, destroyed target");
    auto original=entities;
    Node neon{8,"Neon_Light",&sky},effect{9,"Lighting&PostEffects"},ui{10,"Canvas"},late{11,"beam"};
    entities.emplace(8,Entity{&neon,"SkinnedMeshRenderer",false,true});
    entities.emplace(9,Entity{&effect,"ParticleSystemRenderer",false,true});
    entities.emplace(10,Entity{&ui,"SpriteRenderer"});
    entities.at(7).blocked=true;
    Photo("photoKeep",-1);assert(undo.back().size()==4&&entities.at(10).enabled&&entities.at(6).enabled);
    for(int id:{7,8,9})Change(entities.at(id),true,-1);
    Photo("photoKeep",-1,0x00ff00);
    assert(backgroundOn&&rgba[1]==1&&entities.at(7).hidden&&entities.at(8).hidden&&entities.at(9).hidden);
    Photo("photoKeep",-1,0xff0000);assert(rgba[0]==1);
    entities.emplace(11,Entity{&late,"LineRenderer"});
    entities.at(8).enabled=true;entities.at(8).hidden=false;
    RefreshBackground(-1);assert(entities.at(11).hidden&&entities.at(8).hidden);
    Change(entities.at(9),true,-1);RefreshBackground(-1);assert(entities.at(9).enabled);
    Change(entities.at(9),false,-1,true);
    RestoreBackground();assert(entities.at(-5).hidden&&entities.at(9).hidden&&entities.at(7).enabled&&entities.at(8).enabled&&entities.at(11).enabled);
    assert(flags==1&&rgba[0]==.2f);
    Photo("photoKeep",-1,0);assert(backgroundOn);
    ++entities.at(6).generation;RefreshBackground(-1);assert(!backgroundOn&&entities.at(7).enabled);
    puts("PASS protected stage, neon skin, particles, UI, late beam, recolor and selective restoration");
    entities=original;undo.clear();
    actor.name="unknown";entities.at(6).type="MeshRenderer";Photo("photoKeep",-1);
    assert(undo.empty()&&entities.at(-5).visible);
    entities=original;entities.at(6).visible=false;Photo("photoKeep",-1);
    assert(undo.back().size()==2&&entities.at(6).enabled);
    entities=original;
    for(auto name:{"Geo_Body","Geo_Hair","Geo_HairProp","VLSkinningRenderer"}){
        hair.name=name;entities.at(6).type="MeshRenderer";Photo("photoKeep",-1);
        assert(undo.back().size()==2&&entities.at(6).enabled);entities=original;
    }
    prop.name="furniture";drum.name="Geo_chair1";staticBatch=nullptr;
    Adjust("prop00+",-5);assert(propCount==1);ResetProps(0);
    drum.name="Geo_cube0";Adjust("prop21+",-5);assert(propCount==1);ResetProps(0);
    puts("PASS non-prefixed chair/cube, stale camera visibility, character names and skin fallback");
    actor.name="mdl_chr_one";entities.at(7).locked=true;Photo("photoKeep",-1);
    assert(undo.back().size()==1&&undo.back()[0].id==-5&&entities.at(6).visible&&entities.at(7).visible);
    entities=original;Photo("photoHide",-1);assert(undo.back().size()==1&&undo.back()[0].id==6);
    entities=original;Photo("photoModel",-1);assert(undo.back().size()==2&&entities.at(-5).visible);
    puts("PASS isolate model, keep/hide character, lock and no-subject guard");
}
