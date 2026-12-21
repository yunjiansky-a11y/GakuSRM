namespace Actors {
struct Pose : Studio::Prop {
    unsigned axes[3]{};
    Vec3 offset[3]{};
    int source=0;
    uint64_t serial=0;
    bool hold=true,relative=false;
    bool edited() const {return axes[0]||axes[1]||axes[2];}
};
std::map<int,Pose> poses;
int anchor=0,rootId=0;
uint64_t generation=0;
void Disarm(){
    if(anchor)handleMode=0;
    anchor=rootId=actorTarget=0;
    actorRelative=false;actorHold=true;
}
void* Resolve(Pose& pose){
    auto it=entities.find(pose.source);
    if(it==entities.end()||it->second.generation!=pose.serial||it->second.locked)return nullptr;
    auto t=pose.transform.get(),p=pose.parent.get();
    if(!t||!p||Invoke(t,g_parent,nullptr)!=(t==p?nullptr:p))return nullptr;
    auto part=Studio::Transform(it->second);
    for(int i=0;part&&i<28;i++,part=Invoke(part,g_parent,nullptr))if(part==t)return t;
    return nullptr;
}
void* Current(){
    if(!anchor||selected.size()!=1||!selected.contains(anchor)||!poses.contains(rootId))return nullptr;
    return Resolve(poses.at(rootId));
}
void Count(){
    heldActors=0;
    for(auto& [key,p]:poses)if(p.hold&&p.edited())++heldActors;
}
void Configure(bool hold,bool relative){
    if(!Current()){Report("请先绑定角色");return;}
    auto& p=poses.at(rootId);
    actorHold=p.hold=hold;
    actorRelative=p.relative=relative;
    Count();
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
// "hkne | CampusActorController[0]" names an actor instance, not a shared rig.
bool CampusController(const std::string& lower){
    constexpr std::string_view marker="campusactorcontroller[";
    auto i=lower.rfind(marker);
    if(i==std::string::npos||!lower.ends_with(']'))return false;
    if(i&&!(i>=2&&lower.compare(i-2,2,"| ")==0))return false;
    i+=marker.size();
    return i<lower.size()-1&&lower.find_first_not_of("0123456789",i)==lower.size()-1;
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
        int parts=0,skin=0,knownBones=0,characterParts=0;
        std::set<int> roots;
        std::set<void*> bodyBranches,headBranches;
        std::string foreignBranch;
        std::set<int> coreBones;
        std::map<int,std::string> accessoryBones;
        bool merged=false,hips=false;
        bool head=false,locked=false,blocked=false,boneOutside=false;
    };
    std::map<void*,Group> groups;
    std::map<void*,std::string> names;
    auto name=[&](void* p)->const std::string&{
        auto [it,added]=names.try_emplace(p);
        if(added)it->second=Lower(GetName(p));
        return it->second;
    };
    void* controller=nullptr;
    for(auto p:chain){
        groups[p];
        if(!controller&&CampusController(name(p)))controller=p;
    }
    bool recognized=false;
    for(auto& [key,e]:entities){
        if(!e.active||(e.type!="MeshRenderer"&&e.type!="SkinnedMeshRenderer"))continue;
        auto p=Studio::Transform(e);bool skin=e.type=="SkinnedMeshRenderer";
        if(!p)continue;
        std::set<void*> bones;
        int boneId=0;bool hips=false,merged=false;
        if(skin&&rootBone)if(auto r=e.root.get()){
            auto b=Invoke(r,rootBone,nullptr);
            if(b)boneId=GetId(b);
            for(int i=0;b&&i<48;i++,b=Invoke(b,g_parent,nullptr)){
                if(!bones.insert(b).second)break;
                const auto& label=name(b);
                hips|=label=="j_hips"||label=="j_bip_c_hips"||label=="bip001"||
                      label=="hips"||label=="bip001 pelvis";
            }
        }
        int body=0,model=0;bool head=false,character=false,bad=false;
        void* child=nullptr;
        for(int i=0;p&&i<36;i++,child=p,p=Invoke(p,g_parent,nullptr)){
            auto& n=name(p);int role=Role(n);
            if(role==1&&(!body||n.starts_with("mdl_chr_")))body=GetId(p);
            if(role==2)head=true;
            if(Named(n)&&!role&&!model)model=GetId(p);
            merged|=n=="vlskinningrenderer";
            character|=role||Named(n)||n=="vlskinningrenderer"||n=="bip001"||n=="j_hips";
            bad|=(p!=controller&&CampusController(n))||Unsafe(n)||n.starts_with("mdl_prp_")||n.starts_with("geo_floor");
            auto found=groups.find(p);if(found==groups.end())continue;
            auto& g=found->second;
            if(CampusController(n)){
                auto branch=child?name(child):std::string{};
                const bool torso=branch=="root_body";
                const bool cranial=branch=="root_hair"||branch=="root_face"||branch=="root_head";
                if(torso)g.bodyBranches.insert(child);
                if(cranial)g.headBranches.insert(child);
                if(torso||cranial){
                    if(boneId)g.coreBones.insert(boneId);
                }else if(!child||body||model||branch.starts_with("root_body")||branch.starts_with("root_hair")||
                         branch.starts_with("root_face")||branch.starts_with("root_head")){
                    g.foreignBranch=child?GetName(child):"控制器自身";
                }else if(skin){
                    // Extra skinned attachments must share a verified branch's bone.
                    if(!branch.starts_with("root_"))g.foreignBranch=GetName(child);
                    else g.accessoryBones[boneId]=GetName(child);
                }
                // Static accessories do not contribute a bone or identify the actor.
                // The common lock, environment and nested-controller guards still apply.
            }
            if(body)g.bodies.insert(body);
            if(model)g.models.insert(model);
            g.parts++;g.skin+=skin;g.head|=head;
            if(boneId){g.roots.insert(boneId);++g.knownBones;}
            g.characterParts+=character;
            g.merged|=merged;g.hips|=hips;
            g.locked|=e.locked;g.blocked|=bad;
            g.boneOutside|=!bones.empty()&&!bones.contains(p);
            if(key==id&&(character||skin))recognized=true;
        }
    }
    if(!recognized){Report("请点选身体、脸、头发或蒙皮部件");return;}
    void* chosen=nullptr;int best=0;std::string choices;bool ambiguous=false;
    std::string reason;
    for(size_t i=1;i<chain.size()&&i<28;i++){
        auto t=chain[i];auto& g=groups.at(t);auto& n=name(t);
        if(Unsafe(n)){
            if(reason.empty())reason="已到场景边界 "+n+"，请改选身体主网格";
            break;
        }
        bool explicitRoot=Named(n)&&!Role(n);
        if(g.bodies.size()>1||g.models.size()>1){ambiguous=true;break;}
        if(g.locked){reason="角色层级包含锁定部件，请先检查锁定列表";break;}
        if(g.blocked){reason="候选层级包含场景或道具节点，已阻止整体移动";break;}
        // Stop at the controller. Hair bones may live in Root_Body, but all
        // reported roots must stay inside this one actor, even on manual bind.
        if(controller&&t!=controller)continue;
        if(controller){
            chosen=nullptr;choices.clear();
            if(g.boneOutside||g.skin!=g.knownBones)reason="角色骨骼缺失或位于控制器之外";
            else if(!g.foreignBranch.empty())reason="未确认所属角色的分支 "+g.foreignBranch;
            else if(g.bodyBranches.size()!=1||g.headBranches.empty()||
                    g.bodies.size()!=1||!g.head||g.coreBones.empty())reason="缺少独立身体或头部分支";
            else if(auto bad=std::find_if(g.accessoryBones.begin(),g.accessoryBones.end(),
                [&](const auto& item){return !g.coreBones.contains(item.first);});bad!=g.accessoryBones.end())
                reason="附属分支未共用角色骨骼 "+bad->second;
            else if(GetId(t)&&(!manual||manual==GetId(t))){
                chosen=t;
                choices="["+std::to_string(GetId(t))+",\""+JsonEscape(GetName(t))+"\","+std::to_string(g.parts)+"]";
            }else reason="角色控制器已变化，请重新选择";
            break;
        }
        if(g.boneOutside){reason="骨骼在 "+n+" 层级之外，未找到安全的共同父节点";continue;}
        if(!GetId(t))continue;
        // Unusual root names and combined skins are manual only. Require a
        // common skeleton or independently identified body and head parts.
        const bool top=i+1==chain.size();
        const bool shared=g.skin>=2&&g.skin==g.knownBones&&g.roots.size()==1;
        const bool combined=g.parts==1&&g.skin==1&&g.merged&&g.hips&&g.knownBones==1;
        const bool complete=g.skin>=2&&g.head&&g.bodies.size()==1&&g.characterParts==g.parts;
        const bool verified=combined||(shared&&g.skin==g.parts&&(g.hips||g.characterParts==g.parts))||
            (complete&&(g.knownBones==0||shared||n=="rig"||n=="armature"||n=="skeleton"));
        if(!explicitRoot&&((g.parts<2&&!combined)||(!g.skin&&!g.head&&g.bodies.empty())||
            (top&&(!verified||Invoke(t,g_parent,nullptr)))))continue;
        if(Role(n)==2||(Role(n)==1&&!g.head&&!combined))continue;
        const bool manualOnly=!explicitRoot&&(top||combined);
        int score=(!g.bodies.empty()&&g.head?5:0)+(explicitRoot?4:0)+(g.skin>=2?2:0);
        if(!choices.empty())choices+=",";
        choices+="["+std::to_string(GetId(t))+",\""+JsonEscape(GetName(t))+"\","+std::to_string(g.parts)+"]";
        if(manual?GetId(t)==manual:(!manualOnly&&score>best&&score>=4)){
            chosen=t;best=score;
            if(manual)break;
        }
    }
    actorChoices="["+choices+"]";
    if(!chosen){
        if(choices.empty()&&!ambiguous){
            // Include the actual chain in the picker log and panel, without
            // storing transform pointers outside this binding attempt.
            if(reason.empty())reason="未确认独立骨架";
            reason+=" · "+GetName(tr);
            for(size_t j=1;j<chain.size()&&j<28;j++){
                auto t=chain[j];auto& g=groups.at(t);
                if(j<=2||j+1==chain.size())reason+=" → "+GetName(t)+"("+std::to_string(g.parts)+"件/"+
                    std::to_string(g.skin)+"蒙皮/"+std::to_string(g.roots.size())+"骨根)";
                else if(j==3)reason+=" → …";
                if(Unsafe(name(t)))break;
            }
            if(chain.size()==1)reason+=" · 无可用父节点";
        }
        Report(!choices.empty()?"请从候选父节点中选择角色层级，确认后绑定":ambiguous?
            "检测到多个身体或角色，请改选更靠近角色的部件":(!reason.empty()?reason:"未找到身体与头部的共同层级，请单选身体主网格"));
        return;
    }
    int key=GetId(chosen);auto parent=Invoke(chosen,g_parent,nullptr);
    if(parent&&!GetId(parent))return;
    auto [entry,fresh]=poses.try_emplace(key,Pose{{Root(chosen),Root(parent?parent:chosen)}});
    if(!fresh&&(entry->second.transform.get()!=chosen||entry->second.parent.get()!=(parent?parent:chosen))){
        Report("角色已重新挂载，请还原后重试");return;
    }
    auto& pose=entry->second;
    pose.source=id;pose.serial=entities.at(id).generation;
    actorRelative=pose.relative;actorHold=pose.hold;
    anchor=id;generation=entities.at(id).generation;actorTarget=id;rootId=key;
    Report("已绑定角色 · "+GetName(chosen)+" #"+std::to_string(key)+" · "+std::to_string(groups.at(chosen).parts)+" 个部件");
}
// Preserve the original axis proportions and handedness; never cross zero.
bool Scale(Vec3& v,float delta){
    float factor=1.f+delta;
    if(!std::isfinite(factor)||factor<=0){Report("缩放倍率必须大于零");return false;}
    v.x*=factor;v.y*=factor;v.z*=factor;
    return true;
}
float& Axis(Vec3& v,int i){return i==0?v.x:i==1?v.y:v.z;}
bool Same(float a,float b,int k){
    return std::abs(k==1?std::remainder(a-b,360.f):a-b)<=.0001f;
}
bool Valid(Vec3 v,int k){
    for(float n:{v.x,v.y,v.z})
        if(!std::isfinite(n)||std::abs(n)>10000||(k==2&&(std::abs(n)<.01f||std::abs(n)>10.f)))return false;
    return true;
}
bool Holding(){return heldActors>0;}
bool Apply(void* t,Pose& pose,int k,Vec3 desired,unsigned edits,bool restore=false){
    auto& f=pose.fields[k];
    auto mask=pose.axes[k];
    Vec3 current{};
    if(!Studio::api.read[k]||!Studio::api.write[k]||!Value(t,Studio::api.read[k],current)||
       !Studio::Equal(current,current,k)){Report("无法读取角色变换");return false;}
    Vec3 next=current,base=current,offset=pose.offset[k];
    for(int i=0;i<3;++i){
        const unsigned bit=1u<<i;
        bool owned=(mask&bit)&&Same(Axis(current,i),Axis(f.last,i),k);
        if(owned)Axis(base,i)=Axis(f.original,i);
        if(restore)continue;
        if(!owned&&!pose.hold)mask&=~bit;
        if(edits&bit)Axis(next,i)=Axis(desired,i);
        else if(mask&bit){
            // Repeated tick/render reads of our own write must not compound it.
            if(owned||!pose.relative)Axis(next,i)=Axis(f.last,i);
            else if(k==2)Axis(next,i)=Axis(base,i)*Axis(offset,i);
            else Axis(next,i)=Axis(base,i)+Axis(offset,i);
        }
        if(!restore&&((edits&bit)||(!pose.relative&&(mask&bit)))){
            auto a=Axis(base,i),b=Axis(next,i);
            if(k==2&&(!(a*b>0)||std::abs(a)<.00001f)){Report("缩放不能翻转或经过零");return false;}
            Axis(offset,i)=k==2?b/a:k==1?std::remainder(b-a,360.f):b-a;
        }
    }
    if(restore)next=base;
    if(!Studio::Equal(next,current,k)){
        if(!Valid(next,k)){Report(k==2?"角色缩放须在 0.01 至 10 之间":"角色变换数值超出范围");return false;}
        if(!GameLine::One(t,Studio::api.write[k],&next)){
            Report("角色变换写入失败，请重新绑定");return false;
        }
        Vec3 actual{};
        if(!Value(t,Studio::api.read[k],actual)||!Studio::Equal(actual,next,k)){
            Report("写入后回读不一致，已暂停保持，请检查动画或插件冲突");return false;
        }
        next=actual;
        painted=0;
    }
    pose.offset[k]=offset;
    f.original=base;f.last=next;
    pose.axes[k]=restore?0:(mask|edits);
    f.active=pose.axes[k]!=0;
    return true;
}
void Maintain(void* early=nullptr){
    if(!Holding())return;
    bool changed=false;
    for(auto& [id,p]:poses){
        if(!p.hold||!p.edited())continue;
        if(early&&(!p.axes[2]||p.transform.get()!=early))continue;
        auto t=Resolve(p);if(!t)continue;
        for(int k=0;k<3;++k)if(p.axes[k]&&!Apply(t,p,k,{},0)){
            p.hold=false;if(id==rootId)actorHold=false;
            changed=true;break;
        }
    }
    if(changed){Count();Publish();}
}
bool Write(int k,Vec3 next,Vec3 start){
    auto t=Current();
    if(!t||k<0||k>2){Report("角色绑定已失效");return false;}
    unsigned mask=0;
    for(int i=0;i<3;i++)if(!Same(Axis(next,i),Axis(start,i),k))mask|=1u<<i;
    if(!mask)return true;
    bool ok=Apply(t,poses.at(rootId),k,next,mask);
    Count();return ok;
}
// Cancelling a drag must release newly claimed axes, while keeping any
// targets that were already held when the mouse went down.
unsigned HeldAxes(int k){return poses.contains(rootId)?poses.at(rootId).axes[k]:0;}
bool CancelDrag(int k,Vec3 start,unsigned previous){
    auto t=Current();if(!t)return false;
    auto& pose=poses.at(rootId);
    auto& field=pose.fields[k];
    auto mask=pose.axes[k];
    Vec3 desired=field.original;
    for(int i=0;i<3;++i)if(previous&(1u<<i))Axis(desired,i)=Axis(start,i);
    if(!Apply(t,pose,k,desired,mask|previous))return false;
    pose.axes[k]=previous;field.active=previous!=0;Count();
    return true;
}
void Move(const std::string& cmd,int id){
    auto t=Current();
    if(!t||id!=anchor||cmd.size()!=8){Report("请先绑定当前角色");return;}
    int k=cmd[5]-'0',axis=cmd[6]-'0';Vec3 v{};
    if(k<0||k>2||axis<0||axis>2||!Studio::api.read[k]||!Value(t,Studio::api.read[k],v))return;
    Vec3 start=v;
    float delta=(steps[k]>0?steps[k]:k==1?5.f:.05f)*(cmd[7]=='+'?1:-1);
    if(k==2){if(!Scale(v,delta))return;}
    else if(k==1)v.y+=delta;
    else if(!Arrange::Translate(t,v,axis,delta)){Report("角色坐标转换失败，请切换到父节点坐标");return;}
    if(Write(k,v,start))Report("角色已调整 · #"+std::to_string(rootId));

}
void Reset(bool all){
    if(!all&&!Current()){Report("请先绑定目标角色");return;}
    bool ok=true;
    std::erase_if(poses,[&](auto& p){
        if(!all&&p.first!=rootId)return false;
        auto& pose=p.second;
        if(!entities.contains(pose.source)||entities.at(pose.source).generation!=pose.serial)return true;
        auto t=pose.transform.get(),parent=pose.parent.get();
        if(!t||!parent||Invoke(t,g_parent,nullptr)!=(parent==t?nullptr:parent))return true;
        bool done=true;
        for(int k=0;k<3;k++)if(pose.axes[k]&&!Apply(t,pose,k,{},0,true))done=ok=false;
        if(!done)return false;
        return true;
    });
    Disarm();Count();Report(ok?"已还原角色，保留外部改动":"部分角色属性还原失败");
}
void Poll(){
    if(anchor&&!Current()){Disarm();Publish();}
    Maintain();
    static uint64_t next=0;auto now=GetTickCount64();
    if(poses.empty()||now<next)return;
    next=now+500;
    if(std::erase_if(poses,[](auto& item){
        auto& p=item.second;
        auto it=entities.find(p.source);
        if(it==entities.end()||it->second.generation!=p.serial)return true;
        bool a=false,b=false;
        auto t=p.transform.get(&a),parent=p.parent.get(&b);
        if(a||b)return false;
        return !t||!parent||Invoke(t,g_parent,nullptr)!=(t==parent?nullptr:parent);
    })){Count();Publish();}
}
}
