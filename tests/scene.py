"""Compile production scene dispatch, request parsing and batch handling with mock objects."""
from pathlib import Path
import subprocess,tempfile
s=(Path(__file__).resolve().parents[1]/'src/GakuSRM.cpp').read_text()
def between(a,b):
    i=s.index(a)
    return s[i:s.index(b,i)]
code=r'''
#include <bits/stdc++.h>
struct Item{bool active=true,protectedNode=false;};
struct Obj{int id,writes=0;bool active=true,alive=true,fail=false,parent=true;};
struct Root{uintptr_t identity;Obj* ptr;Obj* get()const{return ptr->alive?ptr:nullptr;}};
struct {int setActive=1,getActive=2;} g_api;
int GetId(Obj* o){return o->id;}
void Log(const char*,...){}
void Invoke(Obj* o,int,void** args,bool* ok){
    *ok=!o->fail;
    if(*ok){++o->writes;o->active=*static_cast<bool*>(args[0]);}
}
bool Value(Obj* o,int,bool& out){out=o->active&&o->parent;return true;}
using GakuStatus=int;
constexpr int GAKU_OK=0,GAKU_E_SIZE=-3,GAKU_E_INVALID_ARGUMENT=-1;
'''
code+=between('std::mutex g_mutex;', 'std::atomic<bool> g_showAll')
code+=between('long long JsonInt(', 'bool JsonBool(')
code+=between('GakuStatus WebHandleMessage(', 'if (method == "picker.state")')
code+=between('else if (method == "scene.hide"', 'else if (method == "scene.setShowAll")')[5:]
code+=between('std::string response = "{\\"v\\":1,\\"type\\":\\"response', '// ------------------------------------------------------ resource service')
code+=r'''
int main(){
    assert((JsonIds(R"({"ids" : [ -5, 8 ],"v":1})")==std::vector<int>{-5,8}));
    assert(JsonIds(R"({"ids":[],"v":1})").empty());
    for(auto bad:{"5,","5.0","2147483648","-2147483649","5,null","05","0","-01"})
        assert(JsonIds(std::string("{\"ids\":[")+bad+"]}").empty());
    Obj a{-5},b{5},guarded{8};
    for(auto o:{&a,&b,&guarded}){
        g_sceneIndex[o->id]=g_items.size();
        g_items.push_back({true,o==&guarded});
        g_objects.push_back({o->id,{uintptr_t(o),o}});
    }
    auto send=[](const char* msg){
        char out[128];uint32_t size=0;
        auto before=g_sceneRequests.size();
        assert(WebHandleMessage(nullptr,msg,0,nullptr,&size)==GAKU_E_SIZE&&size==128);
        assert(WebHandleMessage(nullptr,msg,127,out,&size)==GAKU_E_SIZE&&g_sceneRequests.size()==before);
        assert(WebHandleMessage(nullptr,msg,128,out,&size)==GAKU_OK);
    };
    auto flush=[](){SceneBatch b;b.swap(g_sceneRequests);ApplyScene(b);};
    b.active=false;
    send(R"({"method":"scene.hide","ids":[-5,8]})");
    send(R"({"method":"scene.show","ids":[5]})");
    flush();assert(!a.active&&b.active&&guarded.writes==0&&a.writes==1&&b.writes==1);
    RequestScene(-5,true);RequestScene(-5,false);flush();assert(!a.active&&a.writes==2);
    RequestScene(-5,true);g_objects[0].second.identity++;flush();assert(a.writes==2);
    RequestScene(8,false);g_ignoreProtection=true;flush();assert(guarded.writes==0);
    RequestScene(8,false);g_ignoreProtection=false;flush();assert(guarded.writes==0);
    b.fail=true;RequestScene(5,false);flush();assert(g_items[1].active);
    b.fail=false;b.parent=false;RequestScene(5,true);flush();assert(!g_items[1].active);
    b.alive=false;RequestScene(5,false);flush();assert(b.writes==2);
    puts("PASS signed IDs, RPC probes, mixed batch, ID reuse, protections, parent and readback");
}
'''
with tempfile.TemporaryDirectory() as d:
    subprocess.run(['g++','-std=c++20','-fsanitize=undefined','-x','c++','-','-o',d+'/scene'],input=code.encode(),check=True)
    subprocess.run([d+'/scene'],check=True)
