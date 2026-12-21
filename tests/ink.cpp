#include <bits/stdc++.h>
struct Obj {int id;float width=1;bool live=true;void* parent=nullptr;void* slots[2]{};};
struct Root{
    uintptr_t identity;int id;
    Root(void* p):identity(uintptr_t(p)),id(((Obj*)p)->id){}
    void* get(bool* u=nullptr)const{if(u)*u=false;return ((Obj*)identity)->live?(void*)identity:nullptr;}
};
int GetId(void* p){return ((Obj*)p)->id;}
struct Array{uintptr_t pad[4]{};void* slots[2];};
std::deque<Array> arrays;
std::deque<Obj> objects;
int tokens[20];
void *gameAssembly{},*g_parent=tokens,*destroy=tokens+1;
struct API{
    int (*arrayLength)(void*)=[](void*){return 2;};
    void* (*stringNew)(const char*)=[](const char* p){return (void*)p;};
}g_api;
void* (*allocate)(void*){};
namespace Copies{void *materials=tokens+2,*setMaterials=tokens+3;}
namespace Surface{
void *materialClass{},*property=tokens+4,*get{},*set{},*instantiate=tokens+5,*ctor{};
bool ReadSlot(void*,void*&){return false;}
}
void* Invoke(void* p,void* method,void** a){
    if(method==g_parent)return ((Obj*)p)->parent;
    if(method==Copies::materials){
        auto& v=arrays.emplace_back();memcpy(v.slots,((Obj*)p)->slots,sizeof(v.slots));return &v;
    }
    assert(method==Surface::instantiate);
    auto& m=objects.emplace_back(*(Obj*)a[0]);m.id=100+objects.size();return &m;
}
namespace GameLine{
bool One(void* r,void* method,void* a){
    if(method==destroy)((Obj*)a)->live=false;
    else{assert(method==Copies::setMaterials);memcpy(((Obj*)r)->slots,((Array*)a)->slots,sizeof(Array::slots));}
    return true;
}
bool Call(void* m,void*,void** args){((Obj*)m)->width=*(float*)args[1];return true;}
}
template<class T>T Resolve(void*,const char*){return [](void*,void** slot,void* v){*slot=v;};}
void* Exact(void*,void*,const char*,std::initializer_list<const char*>){return tokens+6;}
bool Value(void* m,void*,bool& v,void** args){v=((Obj*)m)->width>0&&!strcmp((char*)args[0],"_OutlineWidth");return true;}
bool Value(void* m,void*,float& v,void**){v=((Obj*)m)->width;return true;}
struct Part{Root root;bool active=true,locked=false;std::string type="SkinnedMeshRenderer";};
std::map<int,Part> entities;
namespace Studio{void* Transform(Part& e){return e.root.get();}}
namespace Actors{
struct Pose{Root transform;int axes[3]{0,0,7};struct{float x=1;}offset[3];};
std::map<int,Pose> poses;
int rootId=1;void* Current(){return poses.at(rootId).transform.get();}
}
int actorTarget=3;
uint64_t GetTickCount64(){static int now=0;return now+=1600;}
void Log(const char*,...){}
void Report(std::string){}
void Publish(){}
#include "../src/ActorInk.inl"
int main(){
    Obj a{1},b{2},src{10,4},other{11,0},external{12,9},r{3,1,true,&a,{&other,&src}},q{4,1,true,&b,{&src,&other}};
    entities.emplace(3,Part{&r});entities.emplace(4,Part{&q});
    Actors::poses.emplace(1,Actors::Pose{Root(&a)});Actors::poses.emplace(2,Actors::Pose{Root(&b)});
    Ink::Bind();Ink::Command(4,"ink:0");assert(Ink::edits.empty());
    Ink::Command(3,"ink:151");auto m=(Obj*)r.slots[1];
    assert(m!=&src&&m->width==2&&q.slots[0]==&src&&r.slots[0]==&other&&src.width==4);
    auto& k=Actors::poses.at(1).offset[2].x;k=2;Ink::Poll();Ink::Poll();assert(m->width==1);
    k=.5;Ink::Poll();assert(m->width==2);
    Actors::rootId=2;actorTarget=4;Ink::Command(4,"ink:0");assert(((Obj*)q.slots[0])->width==0&&m->width==2);
    Ink::Command(4,"inkReset");assert(q.slots[0]==&src);
    r.slots[1]=&external;Ink::Poll();assert(!Ink::Count(Ink::edits.at(1)));
    assert(Ink::Clear(0)&&r.slots[1]==&external&&!m->live);
    Ink::Command(4,"ink:55");Actors::poses.erase(2);Ink::Poll();
    assert(q.slots[0]==&src&&Ink::edits.empty());
    std::cout<<"PASS shared source isolation, slots, scale compensation, reset, external swap and scene cleanup\n";
}
