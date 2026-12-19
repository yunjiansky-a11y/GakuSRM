#include <bits/stdc++.h>
#include "../src/GakuPlugin.h"
struct {bool ready=true;} g_api;
bool focus=true,drag=false,gameLine=false;
int GameWindow(){return focus;}
std::atomic<uint64_t> textInputUntil{};
uint64_t GetTickCount64(){return 10;}
std::vector<std::string> actions;
void Queue(std::string action,int){actions.push_back(action);}
void Log(const char*,...){}
std::vector<GakuHotkeyBinding> keys;
int removed=0;
GakuStatus reg(void*,const GakuHotkeyBinding* key){
    keys.push_back(*key);return key->virtualKey=='8'?GAKU_E_CONFLICT:GAKU_OK;
}
GakuStatus unreg(void*,const char*){removed++;return GAKU_OK;}
GakuHostApi host{};
GakuHostApi* g_host=&host;
#include "../src/PickerKeys.inl"
int main(){
    using namespace PickerKeys;
    auto pressed=[](int c){return Legacy([&](int key){return key==c;});};
    Start();assert(!managed&&!pressed('U')&&!pressed('O')&&pressed('8')==8&&pressed('9')==128);
    host.queryService=[](void*,const char* name,uint32_t v,uint32_t size,void* out)->GakuStatus{
        assert(!strcmp(name,GAKU_SERVICE_HOTKEYS)&&v==GAKU_SERVICE_VERSION&&size==sizeof(service));
        *static_cast<GakuHotkeyService*>(out)={v,size,nullptr,reg,unreg};return GAKU_OK;
    };
    Start();assert(managed&&keys.size()==2&&!pressed('8')&&!pressed('9'));
    assert(keys[0].virtualKey=='8'&&keys[1].virtualKey=='9');
    focus=false;keys[1].callback(nullptr);
    focus=true;drag=true;keys[1].callback(nullptr);
    drag=false;textInputUntil=15;keys[1].callback(nullptr);
    assert(actions.empty());textInputUntil=0;
    keys[1].callback(nullptr);gameLine=true;keys[1].callback(nullptr);
    assert((actions==std::vector<std::string>{"gameLine","windowLine"}));
    Stop();assert(removed==2);
    puts("PASS no U/O, loader conflict respected, no double trigger, focus guards, cleanup");
}
