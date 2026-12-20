namespace Actors {
std::map<int,Studio::Prop> poses;
int anchor=0,rootId=0;
uint64_t generation=0;
void Disarm(){anchor=rootId=0;actorTarget=0;}
void* Current(){
    if(!anchor||selected.size()!=1||!selected.contains(anchor)||!entities.contains(anchor)||
       entities.at(anchor).generation!=generation||entities.at(anchor).locked||!poses.contains(rootId))return nullptr;
    auto& pose=poses.at(rootId);
    auto t=pose.transform.get(),p=pose.parent.get();
    if(!t||!p||Invoke(t,g_parent,nullptr)!=(t==p?nullptr:p))return nullptr;
    auto part=Studio::Transform(entities.at(anchor));
    for(int i=0;part&&i<28;i++,part=Invoke(part,g_parent,nullptr))if(part==t)return t;
    return nullptr;
}
std::string Lower(std::string n){
    for(char& c:n)if(c>='A'&&c<='Z')c+=32;
    return n;
}
int Role(std::string n){
    n=Lower(n);
    if(n.starts_with("geo_body")||n=="body"||n.starts_with("body_")||
       (n.starts_with("mdl_chr_")&&n.find("_body")!=std::string::npos))return 1;
    if(n.starts_with("geo_hair")||n.starts_with("geo_face")||n.starts_with("geo_head")||
       n=="face"||n=="hair"||n=="head"||(n.starts_with("mdl_chr_")&&
       (n.find("_hair")!=std::string::npos||n.find("_face")!=std::string::npos)))return 2;
    return 0;
}
bool Named(const std::string& n){
    return n.starts_with("mdl_chr_")||n.starts_with("chara_")||n.starts_with("chr_")||
        n.starts_with("idol_")||n=="character"||n=="characterroot"||n=="chararoot"||n.starts_with("character_");
}
bool Unsafe(const std::string& n){
    for(auto word:{"camera","stage","scene","canvas","mdl_env_","lighting","background","photostudio","characters","manag"})
        if(n.find(word)!=std::string::npos)return true;
    return n.empty()||n=="world"||n=="environment";
}
void Arm(int id,int manual=0){
    Disarm();actorChoices="[]";actorSource=id;
    if(!findById||!aliveMethod||!id||selected.size()!=1||!selected.contains(id)||!entities.contains(id)||
       entities.at(id).locked){Report("请单选一个未锁定的角色部件");return;}
    auto tr=Studio::Transform(entities.at(id));
    if(!tr){Report("所选节点失效");return;}
    std::vector<void*> chain;
    for(auto p=tr;p&&chain.size()<36;p=Invoke(p,g_parent,nullptr))chain.push_back(p);
    struct Group {
        std::set<int> bodies,models;
        int parts=0,skin=0;bool head=false,blocked=false,boneOutside=false;
    };
    std::map<void*,Group> groups;
    std::map<void*,std::string> names;
    auto name=[&](void* p)->const std::string&{
        auto [it,added]=names.try_emplace(p);
        if(added)it->second=Lower(GetName(p));
        return it->second;
    };
    for(auto p:chain)groups[p];
    bool recognized=false;
    for(auto& [key,e]:entities){
        if(!e.active||(e.type!="MeshRenderer"&&e.type!="SkinnedMeshRenderer"))continue;
        auto p=Studio::Transform(e);bool skin=e.type=="SkinnedMeshRenderer";
        if(!p)continue;
        std::set<void*> bones;
        if(skin&&rootBone)if(auto r=e.root.get()){
            auto b=Invoke(r,rootBone,nullptr);
            for(int i=0;b&&i<48;i++,b=Invoke(b,g_parent,nullptr))bones.insert(b);
        }
        int body=0,model=0;bool head=false,character=false,bad=false;
        for(int i=0;p&&i<36;i++,p=Invoke(p,g_parent,nullptr)){
            auto& n=name(p);int role=Role(n);
            if(role==1&&(!body||n.starts_with("mdl_chr_")))body=GetId(p);
            if(role==2)head=true;
            if(Named(n)&&!role&&!model)model=GetId(p);
            character|=role||Named(n)||n=="vlskinningrenderer"||n=="bip001"||n=="j_hips";
            bad|=Unsafe(n)||n.starts_with("mdl_prp_")||n.starts_with("geo_floor");
            auto found=groups.find(p);if(found==groups.end())continue;
            auto& g=found->second;
            if(body)g.bodies.insert(body);
            if(model)g.models.insert(model);
            g.parts++;g.skin+=skin;g.head|=head;
            g.blocked|=e.locked||bad;
            g.boneOutside|=!bones.empty()&&!bones.contains(p);
            if(key==id&&(character||skin))recognized=true;
        }
    }
    if(!recognized){Report("请点选身体、脸、头发或蒙皮部件");return;}
    void* chosen=nullptr;int best=0;std::string choices;bool ambiguous=false;
    for(size_t i=1;i<chain.size();i++){
        auto t=chain[i];auto& g=groups.at(t);auto& n=name(t);
        if(Unsafe(n))break;
        bool explicitRoot=Named(n)&&!Role(n);
        if(g.bodies.size()>1||g.models.size()>1){ambiguous=true;break;}
        if(g.blocked||g.boneOutside||!GetId(t))continue;
        if(!explicitRoot&&(g.parts<2||(!g.skin&&!g.head&&g.bodies.empty())||i+1==chain.size()))continue;
        if(Role(n)==2||(Role(n)==1&&!g.head))continue;
        int score=(!g.bodies.empty()&&g.head?5:0)+(explicitRoot?4:0)+(g.skin>=2?2:0);
        if(!choices.empty())choices+=",";
        choices+="["+std::to_string(GetId(t))+",\""+JsonEscape(GetName(t))+"\","+std::to_string(g.parts)+"]";
        if(manual?GetId(t)==manual:(score>best&&score>=4)){
            chosen=t;best=score;
            if(manual)break;
        }
    }
    actorChoices="["+choices+"]";
    if(!chosen){
        Report(!choices.empty()?"请从候选父节点中选择角色层级，确认后绑定":ambiguous?
            "检测到多个身体或角色，请改选更靠近角色的部件":"未找到可独立移动的角色层级，检查锁定项或改选身体");
        return;
    }
    int key=GetId(chosen);auto parent=Invoke(chosen,g_parent,nullptr);
    if(parent&&!GetId(parent))return;
    auto [entry,fresh]=poses.try_emplace(key,Studio::Prop{Root(chosen),Root(parent?parent:chosen)});
    if(!fresh&&(entry->second.transform.get()!=chosen||entry->second.parent.get()!=(parent?parent:chosen))){
        Report("角色已重新挂载，请还原后重试");return;
    }
    anchor=id;generation=entities.at(id).generation;actorTarget=id;rootId=key;
    Report("已绑定角色 · "+GetName(chosen)+" #"+std::to_string(key)+" · "+std::to_string(groups.at(chosen).parts)+" 个部件");
}
bool Write(int k,Vec3 next){
    auto t=Current();if(!t||k<0||k>2||!Studio::api.read[k]||!Studio::api.write[k])return false;
    auto& f=poses.at(rootId).fields[k];Vec3 before{};
    if(!Value(t,Studio::api.read[k],before)||!Studio::Equal(next,next,k))return false;
    if(f.active&&!Studio::Equal(before,f.last,k)){Disarm();Report("动画或其他插件已改写该属性，停止调整");return false;}
    for(float v:{next.x,next.y,next.z})if(std::abs(v)>10000||(k==2&&(v<.01f||v>10.f)))return false;
    if(!GameLine::One(t,Studio::api.write[k],&next))return false;
    if(!f.active)f.original=before;
    f.active=true;f.last=next;
    Vec3 actual{};if(Value(t,Studio::api.read[k],actual))f.last=actual;
    painted=0;return true;
}
void Move(const std::string& cmd,int id){
    auto t=Current();
    if(!t||id!=anchor||cmd.size()!=8){Report("请先绑定当前角色");return;}
    int k=cmd[5]-'0',axis=cmd[6]-'0';Vec3 v{};
    if(k<0||k>2||axis<0||axis>2||!Studio::api.read[k]||!Value(t,Studio::api.read[k],v))return;
    float delta=(steps[k]>0?steps[k]:k==1?5.f:.05f)*(cmd[7]=='+'?1:-1);
    if(k==2){v.x+=delta;v.y+=delta;v.z+=delta;}
    else if(k==1)v.y+=delta;
    else if(!Arrange::Translate(t,v,axis,delta))return;
    if(Write(k,v))Report("角色已调整 · #"+std::to_string(rootId));
    else Report("角色变换失败，请核对绑定、动画控制或缩放范围");
}
void Reset(bool all){
    if(!all&&!Current()){Report("请先绑定目标角色");return;}
    bool ok=true;
    std::erase_if(poses,[&](auto& p){
        if(!all&&p.first!=rootId)return false;
        if(!Studio::Reset(p.second,true)){ok=false;return false;}
        return true;
    });
    Disarm();Report(ok?"已还原角色，保留外部改动":"部分角色属性还原失败");
}
void Poll(){
    if(anchor&&!Current()){Disarm();Publish();}
    static uint64_t next=0;auto now=GetTickCount64();
    if(poses.empty()||now<next)return;
    next=now+500;
    std::erase_if(poses,[](auto& p){return !p.second.transform.get()||!p.second.parent.get();});
}
}
