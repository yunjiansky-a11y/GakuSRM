"""Exercise the actual SRM wrapper against an IL2CPP-shaped call recorder."""
from pathlib import Path
import subprocess,sys,tempfile
base=Path(__file__).resolve().parents[1]
cpp=Path(sys.argv[1]) if len(sys.argv)>1 else base/'src/GakuSRM.cpp'
s=cpp.read_text()
invoke=s[s.index('void* Invoke(void* target'):s.index('#include "Managed.inl"')]
managed=(base/'src/Managed.inl').read_text().split('void* Exact(')[0]
code=r'''
#include <bits/stdc++.h>
using DWORD=unsigned;using ULONGLONG=unsigned long long;
struct Vec3{float x,y,z;};
ULONGLONG GetTickCount64(){return 5000;}
void Log(const char*,...){}
int methodKey,objectKey,newObject,lookupKey,aliveKey;
int GetId(void*){return -97;}
void *lastMethod,*lastTarget,*found=&objectKey;
void **lastArgs;
int calls=0;
bool live=true,fail=false;
void* record(void* m,void* t,void** args,void** exc) {
    ++calls;lastMethod=m;lastTarget=t;lastArgs=args;
    if(fail){*exc=&methodKey;return &objectKey;}
    if(m==&lookupKey){
        assert(!t && *static_cast<int*>(args[0])==-97);
        return found;
    }
    if(m==&aliveKey) {assert(!t && args[0]==&objectKey);return &live;}
    return &objectKey;
}
struct Api{decltype(&record) invoke=record;}g_api;
'''+invoke+managed+r'''
int main(){
    void* args[]={&objectKey};
    assert(Invoke(nullptr,&methodKey,args)==&objectKey);
    assert(lastMethod==&methodKey && lastTarget==nullptr && lastArgs==args);
    assert(Invoke(&objectKey,&methodKey,nullptr)==&objectKey);
    assert(lastMethod==&methodKey && lastTarget==&objectKey && !lastArgs);
    assert(!Invoke(&objectKey,nullptr,nullptr) && calls==2);
    bool ok=false;Invoke(nullptr,&methodKey,args,&ok);assert(ok);
    fail=true;assert(!Invoke(nullptr,&methodKey,args,&ok)&&!ok);fail=false;
    aliveMethod=&aliveKey;
    unboxValue=[](void* o){return o;};
    Root r(&objectKey);
    {FrameObjects frame; FrameObjects::Observe(-97,&objectKey);assert(r.get()==&objectKey);}
    assert(!r.get());
    findById=&lookupKey;
    assert(r.get()==&objectKey);
    live=false;assert(!r.get());live=true;
    bool uncertain=false;
    fail=true;assert(!r.get(&uncertain)&&uncertain);fail=false;
    assert(r.get(&uncertain)==&objectKey&&!uncertain);
    found=&newObject;assert(!r.get());
    found=nullptr;assert(!r.get());
    puts("PASS native invoke order, args, null method, exception, frame expiry, destroyed and reused IDs");
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)/'invoke.cpp'
    path.write_text(code)
    subprocess.run(['g++','-std=c++20','-fsanitize=undefined',path,'-o',path.with_suffix('')],check=True)
    subprocess.run([path.with_suffix('')],check=True,cwd=tmp)
