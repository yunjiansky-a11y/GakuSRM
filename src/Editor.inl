// All writes run in the Unity tick. Never modify a shared material in place.
namespace Editor {
using GameLine::One;
using GameLine::Call;
void* Class(const char* n){return g_api.classFromName(coreModule,"UnityEngine",n);}
void* Method(void* c,const char* n,int argc=0){return c?g_api.methodFromName(c,n,argc):nullptr;}
struct Paint {Root renderer,original,copy; std::string spec;};
std::map<int,Paint> paints;
struct Pose {Root transform; Studio::Field fields[3];};
std::map<int,Pose> poses;
void Dispose(void* o){if(o&&destroy)One(nullptr,destroy,o);}
void* Shared(void* r){return r&&Copies::shared?Invoke(r,Copies::shared,nullptr):nullptr;}
void* MaterialSetter(){static auto m=Method(Class("Renderer"),"set_sharedMaterial",1);return m;}
bool ResetPaint(int id){
    auto it=paints.find(id);
    if(it==paints.end())return false;
    auto& p=it->second;
    auto r=p.renderer.get(),m=p.copy.get(),old=p.original.get();
    if(r&&m&&Shared(r)==m){
        if(!old||!One(r,MaterialSetter(),old)||Shared(r)!=old)return false;
    }
    Dispose(m);paints.erase(it);return true;
}
Studio::Color TintColor(int n,float a,float k=1){
    return {((n>>16)&255)*k/255,((n>>8)&255)*k/255,(n&255)*k/255,a};
}
bool PaintOne(int id,const std::string& spec){
    int rgb,alpha,emission,power;char tail;
    if(sscanf(spec.c_str(),"%d,%d,%d,%d%c",&rgb,&alpha,&emission,&power,&tail)!=4||
        unsigned(rgb)>0xffffff||unsigned(alpha)>100||unsigned(emission)>0xffffff||unsigned(power)>800)return false;
    auto it=entities.find(id);
    if(it==entities.end()||it->second.locked||!allocate||!findById||!destroy||
       (it->second.blocked&&!g_ignoreProtection.load()))return false;
    auto r=it->second.root.get(),current=Shared(r);
    if(!current||!MaterialSetter())return false;
    auto prev=paints.find(id);
    if(prev!=paints.end()&&(prev->second.renderer.get()!=r||prev->second.copy.get()!=current))return false;
    auto old=prev==paints.end()?current:prev->second.original.get();
    static auto cls=Class("Material");
    static auto ctor=Exact(gameAssembly,cls,".ctor",{"Material"});
    static auto has=Exact(gameAssembly,cls,"HasProperty",{"String"});
    static auto set=Exact(gameAssembly,cls,"SetColor",{"String","Color"});
    static auto keyword=Exact(gameAssembly,cls,"EnableKeyword",{"String"});
    if(!old||!ctor||!has||!set||!g_api.stringNew)return false;
    auto m=allocate(cls);
    if(!m||!One(m,ctor,old))return false;
    auto color=[&](const char* name,Studio::Color c){
        void* args[]={g_api.stringNew(name),&c};bool yes=false;
        return args[0]&&Value(m,has,yes,args)&&yes&&Call(m,set,args);
    };
    auto tint=TintColor(rgb,alpha*.01f);
    if(!(color("_BaseColor",tint)||color("_Color",tint)||color("_MainColor",tint))||
       (power&&!color("_EmissionColor",TintColor(emission,1,power*.01f)))){
        Dispose(m);return false;
    }
    if(power&&keyword)One(m,keyword,g_api.stringNew("_EMISSION"));
    if(!One(r,MaterialSetter(),m)){Dispose(m);return false;}
    if(Shared(r)!=m){One(r,MaterialSetter(),current);Dispose(m);return false;}
    if(prev!=paints.end())Dispose(current);
    paints.insert_or_assign(id,Paint{Root(r),Root(old),Root(m),spec});
    return true;
}
void* Character(int id){
    auto it=entities.find(id);
    if(it==entities.end()||it->second.locked)return nullptr;
    auto tr=Studio::Transform(it->second);
    for(int i=0;tr&&i<40;++i){
        auto n=GetName(tr);
        for(char& c:n)if(c>='A'&&c<='Z')c+=32;
        if(n.starts_with("mdl_chr_")||n.starts_with("chara_")||n.starts_with("idol_"))return tr;
        tr=Invoke(tr,g_parent,nullptr);
    }
    return nullptr;
}
bool ResetPose(int id){
    auto it=poses.find(id);if(it==poses.end())return false;
    auto t=it->second.transform.get();
    if(t)for(int i=0;i<3;++i){
        auto& f=it->second.fields[i];Vec3 current{};
        if(!f.active)continue;
        if(!Value(t,Studio::api.read[i],current))return false;
        if(Studio::Equal(current,f.last,i)&&!One(t,Studio::api.write[i],&f.original))return false;
        f.active=false;
    }
    poses.erase(it);return true;
}
bool Move(int id,const std::string& cmd){
    auto tr=Character(id);if(!tr||!findById)return false;
    int key=GetId(tr);if(!key)return false;
    if(cmd=="actorReset")return ResetPose(key);
    int k,axis,amount;char tail;
    if(sscanf(cmd.c_str(),"actor:%d,%d,%d%c",&k,&axis,&amount,&tail)!=3||
       unsigned(k)>2||unsigned(axis)>2||amount< -180000||amount>180000)return false;
    auto& a=Studio::api;Vec3 v{};
    if(!Value(tr,a.read[k],v))return false;
    auto [it,fresh]=poses.try_emplace(key,Pose{Root(tr),{}});
    if(it->second.transform.get()!=tr)return false;
    auto& f=it->second.fields[k];
    if(!f.active||!Studio::Equal(v,f.last,k))f.original=v;
    float& n=axis==0?v.x:axis==1?v.y:v.z;
    n+=amount*.001f;
    if(!std::isfinite(n)||(k==2&&(n<.05f||n>5))||(k==0&&std::abs(n)>1000))return false;
    if(!One(tr,a.write[k],&v))return false;
    f.last=v;f.active=true;
    Value(tr,a.read[k],f.last);return true;
}
bool Detach(int id,void* renderer){
    auto it=paints.find(id);
    if(it==paints.end())return true;
    auto original=it->second.original.get();
    return original&&One(renderer,MaterialSetter(),original)&&Shared(renderer)==original;
}
void Prune(){
    for(auto it=paints.begin();it!=paints.end();){
        auto& p=it->second;auto r=p.renderer.get();
        if(!r||Shared(r)!=p.copy.get()){Dispose(p.copy.get());it=paints.erase(it);}
        else ++it;
    }
    std::erase_if(poses,[](const auto& pair){return !pair.second.transform.get();});
}
void Clear(){
    for(auto it=paints.begin();it!=paints.end();)ResetPaint((it++)->first);
    for(auto it=poses.begin();it!=poses.end();)ResetPose((it++)->first);
}
bool Handle(const std::string& cmd){
    if(cmd=="editorReset"){Clear();Report("已尝试还原材质与角色位置");return true;}
    if(!cmd.starts_with("paint:")&&cmd!="paintReset"&&!cmd.starts_with("actor"))return false;
    if(selected.size()!=1){Report("请单选一个部件");return true;}
    int id=*selected.begin();
    bool ok=cmd=="paintReset"?ResetPaint(id):cmd.starts_with("paint:")?PaintOne(id,cmd.substr(6)):Move(id,cmd);
    Report(ok?"已应用编辑":"未修改，请核对锁定、保护、角色根节点或着色器属性");
    return true;
}
}
