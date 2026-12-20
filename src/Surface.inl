// One private material in slot zero per edited renderer. Never mutate the source.
namespace Surface {
struct Style {int rgb=0xffffff,alpha=100,glow=0xffffff,power=0;bool solid=false;};
struct Entry {Root renderer,original,instance;Style style;};
std::map<int,Entry> changes;
void *materialClass{},*instantiate{},*ctor{},*get{},*set{},*property{},*color{},*keyword{};
void *shaderFind{},*shaderCtor{},*supported{},*setColor{};
void Bind(){
    auto shader=g_api.classFromName(coreModule,"UnityEngine","Shader");
    shaderFind=Exact(gameAssembly,shader,"Find",{"String"});
    supported=shader?g_api.methodFromName(shader,"get_isSupported",0):nullptr;
    auto r=g_api.classFromName(coreModule,"UnityEngine","Renderer");
    materialClass=g_api.classFromName(coreModule,"UnityEngine","Material");
    shaderCtor=Exact(gameAssembly,materialClass,".ctor",{"Shader"});
    setColor=materialClass?g_api.methodFromName(materialClass,"set_color",1):nullptr;
    instantiate=Exact(gameAssembly,g_api.classFromName(coreModule,"UnityEngine","Object"),"Instantiate",{"Object"});
    ctor=Exact(gameAssembly,materialClass,".ctor",{"Material"});
    get=r?g_api.methodFromName(r,"get_sharedMaterial",0):nullptr;
    set=r?g_api.methodFromName(r,"set_sharedMaterial",1):nullptr;
    property=Exact(gameAssembly,materialClass,"HasProperty",{"String"});
    color=Exact(gameAssembly,materialClass,"SetColor",{"String","Color"});
    keyword=Exact(gameAssembly,materialClass,"EnableKeyword",{"String"});
}
// Never destroy an assigned material until the renderer is gone or the
// first slot is positively known to have detached it.
bool ReadSlot(void* renderer,void*& slot){
    bool ok=false;
    slot=Invoke(renderer,get,nullptr,&ok);
    return ok;
}
struct Pending {Root renderer,previous,candidate;};
std::map<int,Pending> pending;
bool ResolvePending(int id){
    auto it=pending.find(id);
    if(it==pending.end())return true;
    auto& item=it->second;
    bool uncertain=false;
    auto r=item.renderer.get(&uncertain);
    if(uncertain)return false;
    auto m=item.candidate.get(&uncertain);
    if(uncertain)return false;
    if(m&&r){
        void* slot=nullptr;
        if(!ReadSlot(r,slot))return false;
        if(slot==m){
            auto old=item.previous.get();
            if(!old||!GameLine::One(r,set,old)||!ReadSlot(r,slot)||slot!=old)return false;
        }
    }
    if(m&&!GameLine::One(nullptr,destroy,m))return false;
    pending.erase(it);
    return true;
}
bool Reset(int id){
    bool ok=true;
    for(auto it=pending.begin();it!=pending.end();){
        int key=(it++)->first;
        if((!id||key==id)&&!ResolvePending(key))ok=false;
    }
    std::erase_if(changes,[&](auto& pair){
        if((id&&pair.first!=id)||pending.contains(pair.first))return false;
        auto& e=pair.second;
        bool uncertain=false;
        auto r=e.renderer.get(&uncertain);
        if(uncertain){ok=false;return false;}
        auto m=e.instance.get(&uncertain);
        if(uncertain){ok=false;return false;}
        if(!m)return true;
        void* slot=nullptr;
        if(r&&!ReadSlot(r,slot)){ok=false;return false;}
        if(r&&slot==m){
            auto orig=e.original.get();
            if(!orig||!GameLine::One(r,set,orig)||!ReadSlot(r,slot)||slot!=orig){ok=false;return false;}
        }
        if(!GameLine::One(nullptr,destroy,m)){ok=false;return false;}
        return true;
    });
    return ok;
}
bool Paint(void* m,const char* name,int rgb,float alpha,float gain){
    auto key=g_api.stringNew(name);
    bool exists=false;void* args[]={key};
    if(!key||!Value(m,property,exists,args)||!exists)return false;
    Studio::Color c{((rgb>>16)&255)*gain/255,((rgb>>8)&255)*gain/255,(rgb&255)*gain/255,alpha};
    void* a[]={key,&c};
    return GameLine::Call(m,color,a);
}
bool Apply(int id,Style s){
    auto it=entities.find(id);
    if(it==entities.end()||it->second.locked||it->second.type!="MeshRenderer"||
       (it->second.blocked&&!g_ignoreProtection.load())){Report("请选择未锁定、未受保护的静态网格");return false;}
    auto r=it->second.root.get();auto t=Studio::Transform(it->second);
    if(!r||!t||Studio::Classify(t)==Studio::Kind::Character){Report("无法修改角色或已失效的部件");return false;}
    if(!findById||!aliveMethod||!allocate||!destroy||(!s.solid&&(!ctor&&!instantiate))||!get||!set||(!s.solid&&(!property||!color))||!g_api.stringNew){
        Report("当前游戏缺少材质复制或颜色接口");return false;
    }
    if(!ResolvePending(id)){Report("上次材质写入尚未确认，请稍后重试");return false;}
    auto prev=changes.find(id);
    auto current=Invoke(r,get,nullptr);
    if(!current||!GetId(current)){Report("未找到首个材质");return false;}
    if(prev!=changes.end()&&(prev->second.renderer.get()!=r||prev->second.instance.get()!=current)){
        Reset(id);Report("材质已被外部替换，请重新选择");return false;
    }
    auto orig=prev==changes.end()?current:prev->second.original.get();
    void* m=nullptr;
    if(s.solid){
        if(!orig||!shaderFind||!shaderCtor||!setColor){Report("当前游戏缺少纯色材质接口，请使用原纹理模式");return false;}
        for(auto name:{"Unlit/Color","Universal Render Pipeline/Unlit","Sprites/Default"}){
            void* args[]={g_api.stringNew(name)};
            auto shader=args[0]?Invoke(nullptr,shaderFind,args):nullptr;
            bool ok=true;
            if(!shader||(supported&&Value(shader,supported,ok)&&!ok))continue;
            auto fresh=allocate(materialClass);
            if(!fresh||!GameLine::One(fresh,shaderCtor,shader))continue;
            float gain=s.power*.01f;
            auto mix=[&](int shift){return (((s.rgb>>shift)&255)+gain*((s.glow>>shift)&255))/255.f;};
            Studio::Color c{mix(16),mix(8),mix(0),s.alpha*.01f};
            if(GameLine::One(fresh,setColor,&c)){m=fresh;break;}
            GameLine::One(nullptr,destroy,fresh);
        }
        if(!m){Report("没有可用的纯色着色器，已保留原材质");return false;}
    }else if(orig&&ctor){
        m=allocate(materialClass);
        if(m&&!GameLine::One(m,ctor,orig))m=nullptr;
    }
    if(!m&&orig&&instantiate){
        void* args[]={orig};m=Invoke(nullptr,instantiate,args);
    }
    if(!m||m==orig||m==current){Report("无法创建独立材质");return false;}
    bool base=s.solid||Paint(m,"_BaseColor",s.rgb,s.alpha*.01f,1);
    if(!s.solid)for(auto key:{"_Color","_MainColor","_TintColor","_AlbedoColor","_DiffuseColor"})
        base=Paint(m,key,s.rgb,s.alpha*.01f,1)||base;
    bool glow=!s.solid&&s.power&&Paint(m,"_EmissionColor",s.glow,1,s.power*.01f);
    if(glow&&keyword){auto key=g_api.stringNew("_EMISSION");if(key)GameLine::One(m,keyword,key);}
    if(!GetId(m)||(!base&&!glow)){
        GameLine::One(nullptr,destroy,m);Report("着色器不支持标准颜色属性");return false;
    }
    void* slot=nullptr;
    if(!GameLine::One(r,set,m)||!ReadSlot(r,slot)||slot!=m){
        pending.emplace(id,Pending{Root(r),Root(current),Root(m)});
        Report(ResolvePending(id)?"材质写入失败，已撤回":"材质状态未确认，已保留并等待重试");
        return false;
    }
    if(prev!=changes.end())GameLine::One(nullptr,destroy,current);
    changes.insert_or_assign(id,Entry{Root(r),Root(orig),Root(m),s});
    Report(s.solid?"已用无光照纯色覆盖首个材质槽，原纹理可还原":!base?"仅应用发光":s.power&&!glow?"已应用颜色，着色器没有标准发光属性":"已应用独立材质，透明效果取决于着色器");
    return true;
}
std::string Encode(int id){
    auto it=changes.find(id);
    if(it==changes.end())return {};
    auto& e=it->second;auto r=e.renderer.get();
    if(!r||!e.instance.get()||Invoke(r,get,nullptr)!=e.instance.get())return {};
    auto s=e.style;
    return std::string(s.solid?"S,":"T,")+std::to_string(s.rgb)+","+std::to_string(s.alpha)+","+std::to_string(s.glow)+","+std::to_string(s.power)+",";
}
bool Valid(Style s){return unsigned(s.rgb)<=0xffffff&&unsigned(s.glow)<=0xffffff&&unsigned(s.alpha)<=100&&unsigned(s.power)<=800;}
void Command(const std::string& cmd,int target){
    if(cmd=="surfaceAll"){Report(Reset(0)?"已恢复所有材质":"部分材质未能恢复");return;}
    if(!target||selected.size()!=1||!selected.contains(target)){Report("请重新单选道具");return;}
    if(cmd=="surfaceReset"){Report(Reset(target)?"已恢复当前材质":"材质还原失败");return;}
    Style s;s.solid=cmd.starts_with("tint:S,");
    auto p=cmd.data()+(s.solid?7:5),end=cmd.data()+cmd.size();
    for(auto n:{&s.rgb,&s.alpha,&s.glow,&s.power}){
        auto result=std::from_chars(p,end,*n);
        if(result.ec!=std::errc{}||result.ptr==end||*result.ptr!=',')return;
        p=result.ptr+1;
    }
    if(p==end&&Valid(s))Apply(target,s);
}
void Poll(){
    static uint64_t check=0;auto now=GetTickCount64();
    if((changes.empty()&&pending.empty())||now<check)return;
    check=now+1000;
    for(auto it=pending.begin();it!=pending.end();)ResolvePending((it++)->first);
    std::vector<int> stale;
    for(auto& [id,e]:changes){
        if(pending.contains(id))continue;
        auto r=e.renderer.get();
        void* slot=nullptr;
        if(!r||!e.instance.get()||(ReadSlot(r,slot)&&slot!=e.instance.get()))stale.push_back(id);
    }
    for(int id:stale)Reset(id);
}
}
