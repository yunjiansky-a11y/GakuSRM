// Unity tick only. Never write to shared source materials.
namespace Ink {
void *readFloat{},*writeFloat{},*hasFloat{};
void (*barrier)(void*,void**,void*){};
void Bind(){
    auto c=Surface::materialClass;
    readFloat=Exact(gameAssembly,c,"GetFloat",{"String"});
    writeFloat=Exact(gameAssembly,c,"SetFloat",{"String","Single"});
    hasFloat=Exact(gameAssembly,c,"HasFloat",{"String"});
    barrier=Resolve<decltype(barrier)>(gameAssembly,"il2cpp_gc_wbarrier_set_field");
}
struct Slot {
    Root renderer,source,copy;
    int index;
    const char* property;
    float original;
    bool attached=false;
};
struct Edit {
    Root actor;
    int percent;
    bool automatic;
    float last=-1;
    std::vector<Slot> slots;
};
std::map<int,Edit> edits;
bool ArrayMode(){return barrier&&Copies::materials&&Copies::setMaterials&&g_api.arrayLength;}
void** Slots(void* array){return reinterpret_cast<void**>(static_cast<char*>(array)+0x20);}
bool Fetch(void* r,int index,void*& m){
    if(!ArrayMode())return index==0&&Surface::ReadSlot(r,m);
    auto a=Invoke(r,Copies::materials,nullptr);
    if(!a)return false;
    m=index<int(g_api.arrayLength(a))?Slots(a)[index]:nullptr;
    return true;
}
bool Swap(void* r,int i,void* expected,void* next){
    if(ArrayMode()){
        // sharedMaterials returns a fresh managed array. Preserve every other slot.
        auto a=Invoke(r,Copies::materials,nullptr);
        if(!a||i>=int(g_api.arrayLength(a))||Slots(a)[i]!=expected)return false;
        barrier(a,Slots(a)+i,next);
        if(!GameLine::One(r,Copies::setMaterials,a))return false;
    }else{
        void* current=nullptr;
        if(!Fetch(r,i,current)||current!=expected||!GameLine::One(r,Surface::set,next))return false;
    }
    void* actual=nullptr;
    return Fetch(r,i,actual)&&actual==next;
}
bool Release(Slot& s){
    bool uncertain=false;
    auto r=s.renderer.get(&uncertain);if(uncertain)return false;
    auto m=s.copy.get(&uncertain);if(uncertain||!m)return !uncertain;
    if(r){
        void* current=nullptr;
        if(!Fetch(r,s.index,current))return false;
        if(current==m){
            auto orig=s.source.get();
            if(!orig||!Swap(r,s.index,m,orig))return false;
        }
        if(ArrayMode()){
            auto a=Invoke(r,Copies::materials,nullptr);
            if(!a)return false;
            for(size_t j=0;j<g_api.arrayLength(a);++j)if(Slots(a)[j]==m)return false;
        }
    }
    return GameLine::One(nullptr,destroy,m);
}
bool Clear(int id){
    bool ok=true;
    for(auto it=edits.begin();it!=edits.end();){
        if(id&&it->first!=id){++it;continue;}
        auto& list=it->second.slots;
        for(auto& s:list)s.attached=false;
        std::erase_if(list,Release);
        if(list.empty())it=edits.erase(it);
        else{ok=false;++it;}
    }
    return ok;
}
float Factor(int percent,bool automatic,const Actors::Pose& pose){
    float ratio=automatic&&pose.axes[2]?std::abs(pose.offset[2].x):1.f;
    return percent*.01f/std::clamp(ratio,1.f,10.f);
}
bool Write(Slot& s,void* m,float factor){
    float v=s.original*factor,actual=0;
    void* args[]={g_api.stringNew(s.property),&v};
    return args[0]&&GameLine::Call(m,writeFloat,args)&&Value(m,readFloat,actual,args)&&
           std::abs(actual-v)<=1e-6f;
}
void Add(Edit& edit,void* r,int i,void* orig){
    if(!orig||!GetId(orig)||edit.slots.size()>=96)return;
    for(auto& [id,other]:edits)for(auto& s:other.slots)
        if(s.copy.identity==reinterpret_cast<uintptr_t>(orig))return;
    for(auto key:{"_OutlineWidth","_OutlineWidthBase","_OutlineThickness","_OutlineSize","_OutlineWidthScale","_OutlineWidthMultiplier","_Outline_Width","_LineWidthOutline"}){
        void* args[]={g_api.stringNew(key)};
        bool found=false;float value=0;
        if(!args[0]||!Value(orig,hasFloat?hasFloat:Surface::property,found,args)||!found||
           !Value(orig,readFloat,value,args)||!std::isfinite(value)||value<=0)continue;
        void* a[]={orig};
        auto copy=Surface::instantiate?Invoke(nullptr,Surface::instantiate,a):nullptr;
        if(!copy&&Surface::ctor){
            copy=allocate(Surface::materialClass);
            if(!copy||!GameLine::One(copy,Surface::ctor,orig))return;
        }
        if(!copy||copy==orig||!GetId(copy))return;
        edit.slots.push_back({Root(r),Root(orig),Root(copy),i,key,value});
        auto& s=edit.slots.back();
        s.attached=Write(s,copy,edit.last)&&Swap(r,i,orig,copy);
        if(s.attached)Log("[Ink] renderer=%d slot=%d %s=%g factor=%g",s.renderer.id,i,key,value,edit.last);
        else if(Release(s))edit.slots.pop_back();
        return;
    }
}
int Count(const Edit& e){
    return int(std::count_if(e.slots.begin(),e.slots.end(),[](auto& s){return s.attached;}));
}
std::string State(){
    auto it=edits.find(Actors::rootId);
    if(it==edits.end())return "[100,0,0]";
    auto& e=it->second;
    return "["+std::to_string(e.percent)+","+(e.automatic?"1":"0")+","+std::to_string(Count(e))+"]";
}
void Command(int target,std::string_view cmd){
    auto t=Actors::Current();int id=Actors::rootId;
    if(!t||!id||target!=actorTarget){Report("请先绑定当前角色");return;}
    if(cmd=="inkReset"){
        Report(Clear(id)?"已还原角色材质":"部分材质未能还原，请重试");return;
    }
    int code=0;auto end=cmd.data()+cmd.size();
    auto parsed=std::from_chars(cmd.data()+4,end,code);
    if(parsed.ec!=std::errc{}||parsed.ptr!=end||code<0||code>201)return;
    if(!readFloat||!writeFloat||(!hasFloat&&!Surface::property)||(!Surface::instantiate&&(!Surface::ctor||!allocate))||
       !destroy||!g_api.stringNew||(!ArrayMode()&&(!Surface::get||!Surface::set))){
        Report("缺少材质读写接口，未修改原生描边");return;
    }
    if(!Clear(id)){Report("旧材质尚未恢复，请重试");return;}
    auto& e=edits.emplace(id,Edit{Root(t),code%101,code>=101}).first->second;
    e.last=Factor(e.percent,e.automatic,Actors::poses.at(id));
    for(auto& [key,part]:entities){
        if(!part.active||part.locked||part.type!="SkinnedMeshRenderer")continue;
        auto p=Studio::Transform(part);
        for(int depth=0;p&&p!=t&&depth<28;++depth)p=Invoke(p,g_parent,nullptr);
        if(p!=t)continue;
        auto r=part.root.get();if(!r)continue;
        if(ArrayMode()){
            auto a=Invoke(r,Copies::materials,nullptr);
            if(a)for(int i=0;i<std::min(32,int(g_api.arrayLength(a)));++i)Add(e,r,i,Slots(a)[i]);
        }else{
            void* m=nullptr;if(Surface::ReadSlot(r,m))Add(e,r,0,m);
        }
    }
    int n=Count(e);
    if(!n){Clear(id);Report("未找到可调的描边宽度或写入失败，无法确认黑边来源");return;}
    Report("已修改 "+std::to_string(n)+" 个材质槽，请对比画面"+(ArrayMode()?"":"（仅检测首槽）"));
}
void Poll(){
    static uint64_t next=0;
    auto now=GetTickCount64();
    if(edits.empty()||now<next)return;
    next=now+100;
    static uint64_t verify=0;
    bool check=now>=verify;
    if(check)verify=now+1500;
    bool changed=false;
    for(auto it=edits.begin();it!=edits.end();){
        auto& [id,e]=*it++;
        auto pose=Actors::poses.find(id);
        bool uncertain=false;
        auto t=e.actor.get(&uncertain);if(uncertain)continue;
        if(!t||pose==Actors::poses.end()||pose->second.transform.identity!=e.actor.identity){
            if(Clear(id))changed=true;
            continue;
        }
        auto f=Factor(e.percent,e.automatic,pose->second);
        bool adjust=std::abs(f-e.last)>=.00001f;
        if(!check&&!adjust)continue;
        for(auto& s:e.slots)if(s.attached){
            auto r=s.renderer.get(),m=s.copy.get();void* actual=nullptr;
            if(!r||!m||!Fetch(r,s.index,actual)||actual!=m||(adjust&&!Write(s,m,f))){
                s.attached=false;changed=true;Report("部分材质失效或已替换，请重新应用描边");
            }
        }
        e.last=f;
    }
    if(changed)Publish();
}
}
