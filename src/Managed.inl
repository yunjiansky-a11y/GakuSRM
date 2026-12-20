// All resolution and managed access runs on the loader's Unity tick.
static_assert(sizeof(void*)==8 && sizeof(Vec3)==12);
void* findById{};
void* (*unboxValue)(void*){};
void* (*objectClassOf)(void*){};
const char* (*classNameOf)(void*){};
void* aliveMethod{};
std::atomic<DWORD> unityThread{};
template<class T>
bool Value(void* obj,void* method,T& out,void** args=nullptr)
{
    void* result=Invoke(obj,method,args);
    if (!result || !unboxValue) return false;
    void* data=unboxValue(result);
    if (!data) return false;
    memcpy(&out,data,sizeof(T));
    return true;
}
// Unity objects are only accessed from a fresh enumeration or a live ID lookup.
// The numeric identity cookie is compared only, never converted back to a pointer.
int GetId(void*);
struct FrameObjects {
    static inline thread_local FrameObjects* current{};
    FrameObjects* previous=current;
    std::unordered_map<int,void*> seen;
    FrameObjects(){current=this;}
    ~FrameObjects(){current=previous;}
    static void Observe(int id,void* obj) {
        if(current && id && obj) current->seen[id]=obj;
    }
};
struct Root {
    int id;
    uintptr_t identity;
    explicit Root(void* obj,int known=0):id(known?known:GetId(obj)),identity(reinterpret_cast<uintptr_t>(obj)){
        FrameObjects::Observe(id,obj);
    }
    // A failed lookup is not proof that a Unity object was destroyed.
    void* get(bool* uncertain=nullptr) const {
        if(uncertain)*uncertain=false;
        if(!id) return nullptr;
        void* obj=nullptr;
        if(auto f=FrameObjects::current) {
            auto it=f->seen.find(id);
            if(it!=f->seen.end()) obj=it->second;
        }
        if(!obj && findById) {
            int key=id;
            void* args[]={&key};
            bool ok=false;
            obj=Invoke(nullptr,findById,args,&ok);
            if(!ok&&uncertain)*uncertain=true;
        }
        if(!obj || reinterpret_cast<uintptr_t>(obj)!=identity) return nullptr;
        if(!aliveMethod) return obj;
        bool alive=false;
        void* args[]={obj};
        if(!Value(nullptr,aliveMethod,alive,args)){
            if(uncertain)*uncertain=true;
            return nullptr;
        }
        return alive ? obj:nullptr;
    }
};
void* Exact(HMODULE module,void* cls,const char* name,std::initializer_list<const char*> params)
{
    auto next=Resolve<void*(*)(void*,void**)>(module,"il2cpp_class_get_methods");
    auto methodName=Resolve<const char*(*)(void*)>(module,"il2cpp_method_get_name");
    auto count=Resolve<uint32_t(*)(void*)>(module,"il2cpp_method_get_param_count");
    auto param=Resolve<void*(*)(void*,uint32_t)>(module,"il2cpp_method_get_param");
    auto klass=Resolve<void*(*)(void*)>(module,"il2cpp_class_from_type");
    if (!cls || !next || !methodName || !count || !param || !klass || !classNameOf) return nullptr;
    void* it=nullptr;
    while (void* m=next(cls,&it)) {
        if (strcmp(methodName(m),name) || count(m)!=params.size()) continue;
        unsigned i=0;
        bool ok=true;
        for(auto p:params) {
            auto c=klass(param(m,i++));
            if (!c || strcmp(classNameOf(c),p)) {ok=false; break;}
        }
        if (ok) return m;
    }
    return nullptr;
}
