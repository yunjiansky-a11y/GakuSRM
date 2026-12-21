// All Unity calls are made by Picker::Run or Stop. Never retain a raw object pointer.
namespace Studio {
struct Color {float r,g,b,a;};
struct Methods {
    void *flags{},*setFlags{},*color{},*setColor{},*child{};
    void *read[3]{},*write[3]{};
} api;
struct Background {
    Root camera;
    int flags;
    Color original,applied;
};
std::optional<Background> background;
std::map<int,uint64_t> backdropHidden,seen,anchors;
bool Same(Color a,Color b){
    return std::abs(a.r-b.r)<.0001f&&std::abs(a.g-b.g)<.0001f&&
           std::abs(a.b-b.b)<.0001f&&std::abs(a.a-b.a)<.0001f;
}
bool RestoreBackground(){
    std::erase_if(backdropHidden,[](auto& pair){
        auto it=entities.find(pair.first);
        return it==entities.end()||it->second.generation!=pair.second||!it->second.autoHidden||!it->second.hidden||
               !it->second.root.get()||Change(it->second,true,-1);
    });
    if(!backdropHidden.empty())return false;
    seen.clear();anchors.clear();
    if(!background)return true;
    auto& old=*background;
    if(auto camera=old.camera.get()){
        int flags=0;
        Color color{};
        if(!Value(camera,api.flags,flags)||!Value(camera,api.color,color))return false;
        // Other camera controllers may have taken ownership in the meantime.
        if(Same(color,old.applied)&&!GameLine::One(camera,api.setColor,&old.original))return false;
        if(flags==2&&!GameLine::One(camera,api.setFlags,&old.flags))return false;
    }
    background.reset();backgroundOn=false;
    return true;
}
bool SetBackground(int rgb){
    if(!g_cameraMain||!findById||!aliveMethod||!api.flags||!api.setFlags||!api.color||!api.setColor){
        Report("缺少相机接口，未修改背景");return false;
    }

    auto cam=Invoke(nullptr,g_cameraMain,nullptr);
    int flags=0,solid=2;
    Color original{};
    if(!cam||!GetId(cam)||!Value(cam,api.flags,flags)||!Value(cam,api.color,original)){
        Report("无法读取主相机");return false;
    }
    Color color{((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1};
    if(background&&background->camera.get()!=cam&&!RestoreBackground()){
        Report("无法还原上次背景，请重试");return false;
    }
    if(!background)background.emplace(Background{Root(cam),flags,original,color});
    else background->applied=color;
    backgroundOn=true;
    int appliedFlags=0;
    Color result{};
    if(!GameLine::One(cam,api.setColor,&color)||!GameLine::One(cam,api.setFlags,&solid)||
       !Value(cam,api.flags,appliedFlags)||appliedFlags!=solid||!Value(cam,api.color,result)||!Same(result,color)){
        Report(RestoreBackground()?"相机不接受纯色背景，已撤回":"相机写入异常，请重试恢复背景");return false;
    }
    Report("已设置主相机纯色背景");
    return true;
}
enum class Kind {Other,Character,Prop,Scenery,Interface};
Kind Classify(void* tr){
    Kind result=Kind::Other;
    for(int i=0;tr&&i<32;++i){
        auto n=GetName(tr);
        for(auto& c:n)if(c>='A'&&c<='Z')c+=32;
        if(n=="geo_body"||n=="geo_hair"||n=="geo_hairprop"||n=="geo_face"||
           n=="vlskinningrenderer"||n.starts_with("geo_hair_")||n.starts_with("geo_body_")||
           n.find("mdl_chr_")!=std::string::npos||n.starts_with("chara_")||
           n.starts_with("chr_")||n.starts_with("idol_")||n=="character"||
           n=="bip001"||n=="j_hips"||n=="j_bip_c_hips")return Kind::Character;
        if(n=="ui"||n.starts_with("canvas")||n.starts_with("ui_")||n.starts_with("uicamera"))return Kind::Interface;
        if(n.starts_with("mdl_prp_"))result=Kind::Prop;
        if(result==Kind::Other){
            for(auto token:{"lighting&posteffects","env_","stg-","cmn-","eff_","decal","stage","floor",
                            "background","light","neon","laser","beam","spot","rimlight","wall","effect"})
                if(n.find(token)!=std::string::npos){result=Kind::Scenery;break;}
        }
        tr=Invoke(tr,g_parent,nullptr);
    }
    return result;
}
// A missing IL2CPP getter does not establish that the mesh is batched.
const char* BatchError(Entity& e,void* r,Kind kind,bool& known){
    bool batched=false;
    known=staticBatch&&Value(r,staticBatch,batched);
    if(known)return batched?"属于静态合批，无法独立操作":nullptr;
    if(e.privateCopy||e.name.starts_with("Geo_")||kind==Kind::Prop)return nullptr;
    return "无法核对静态合批，且未识别出独立几何部件";
}
void* Transform(Entity& e){
    auto r=e.root.get();
    auto go=r?Invoke(r,ownerMethod,nullptr):nullptr;
    return go?Invoke(go,g_getTransform,nullptr):nullptr;
}
bool Photo(const std::string& cmd,int mask,int rgb=-1){
    bool isolate=cmd=="photoKeep";
    bool refresh=rgb==-2;
    if(cmd=="photoModel"&&selected.size()!=1){Report("请单选一个模型部件");return false;}
    bool model=cmd=="photoModel";
    int key=model?GroupKey(entities.at(*selected.begin()),false):0;
    if(model&&!key){Report("无法可靠识别模型，请手动扩选后使用仅显示选中");return false;}
    std::set<int> subjects,eligible,scenery;
    size_t skins=0,recognized=0;
    for(auto& [id,e]:entities){
        // isVisible is a render-frame hint. It can be stale while WebView has focus.
        bool skin=e.type=="SkinnedMeshRenderer";
        if(!e.active||!e.enabled||e.hidden||(!isolate&&!skin&&e.type!="MeshRenderer"))continue;
        if(refresh){
            auto it=seen.find(id);
            if(it!=seen.end()&&it->second==e.generation&&!e.autoHidden)continue;
        }
        if(rgb!=-1)seen[id]=e.generation;
        auto tr=Transform(e);
        if(!tr)continue;
        auto kind=Classify(tr);
        if(kind==Kind::Interface)continue;
        bool fx=e.type=="ParticleSystemRenderer"||e.type=="LineRenderer"||e.type=="TrailRenderer";
        bool stage=kind==Kind::Scenery||kind==Kind::Prop;
        if(isolate&&(stage||fx))scenery.insert(id);
        if(mask!=-1&&!(isolate&&(stage||fx))){
            auto obj=e.root.get();
            auto go=obj?Invoke(obj,ownerMethod,nullptr):nullptr;
            int l=0;
            if(!go||!Value(go,layerMethod,l)||unsigned(l)>=32||!(unsigned(mask)&(1u<<l)))continue;
        }
        eligible.insert(id);
        if(skin)++skins;
        if(model){
            if(GroupKey(e,false)==key)subjects.insert(id);
            continue;
        }
        if(kind==Kind::Character){subjects.insert(id);++recognized;}
        else if(isolate&&skin&&!stage)subjects.insert(id);
    }
    if(!refresh)Log("[Pick] studio %s eligible=%zu named=%zu skins=%zu subjects=%zu",cmd.c_str(),
        eligible.size(),recognized,skins,subjects.size());
    if(!refresh&&subjects.empty()){
        Report("未识别角色或模型，未清场。可用网格 "+std::to_string(eligible.size())+
               "，蒙皮 "+std::to_string(skins)+"，可先单选后用“只留此模型”");return false;
    }
    if(rgb>=0){
        if(!SetBackground(rgb))return false;
        anchors.clear();
        for(int id:subjects)anchors[id]=entities.at(id).generation;
    }
    Batch batch;
    size_t locked=0,blocked=0,failed=0;
    for(int id:eligible){
        auto& e=entities.at(id);
        if(subjects.contains(id)!=(cmd=="photoHide"))continue;
        if(e.locked){++locked;continue;}
        bool visual=scenery.contains(id);
        if(Change(e,false,mask,visual)){
            if(rgb!=-1){backdropHidden[id]=e.generation;e.autoHidden=true;}
            batch.push_back({id,e.generation,true,visual});
        }
        else if(e.blocked)++blocked;
        else ++failed;
    }
    auto count=batch.size();
    if(refresh){if(count){ForgetCandidates();hover=0;}return false;}
    if(rgb<0)Remember(std::move(batch));
    ForgetCandidates();hover=0;
    Report(std::string(rgb>=0?"纯色背景 · 主体 ":!model&&!recognized?"按蒙皮保留 ":"主体 ")+std::to_string(subjects.size())+
           "，已隐藏 "+std::to_string(count)+"，锁定 "+std::to_string(locked)+
           "，保护 "+std::to_string(blocked)+"，失败 "+std::to_string(failed));
    return true;
}
void RefreshBackground(int mask){
    if(!background)return;
    auto stale=[](auto& entry){
        auto it=entities.find(entry.first);
        return it==entities.end()||it->second.generation!=entry.second;
    };
    std::erase_if(anchors,stale);
    if(anchors.empty()){
        Report(RestoreBackground()?"原角色已离场，结束纯色背景":"还原背景失败，请重试");
        return;
    }
    std::erase_if(seen,stale);
    std::erase_if(backdropHidden,stale);
    Photo("photoKeep",mask,-2);
}
struct Field {Vec3 original{},last{};bool active=false;};
struct Prop {
    Root transform;
    Root parent;
    Field fields[3]{};
};
std::map<int,Prop> props;
float Component(Vec3 v,int i){return i==0?v.x:i==1?v.y:v.z;}
bool Equal(Vec3 a,Vec3 b,int kind){
    for(int i=0;i<3;i++){
        float d=Component(a,i)-Component(b,i);
        if(!std::isfinite(d)||std::abs(kind==1?std::remainder(d,360.f):d)>.0001f)return false;
    }
    return true;
}
void SyncValues(){
    propState="null";
    if(selected.size()!=1)return;
    int id=*selected.begin();
    auto it=entities.find(id);
    if(it==entities.end()||it->second.type!="MeshRenderer"||it->second.locked)return;
    auto t=Transform(it->second);
    if(!t)return;
    std::string json="{\"id\":"+std::to_string(id)+",\"generation\":\""+std::to_string(it->second.generation)+"\",\"values\":[";
    for(int i=0;i<3;++i){
        Vec3 v{};
        if(!api.read[i]||!Value(t,api.read[i],v)||!Equal(v,v,i))return;
        if(i)json+=",";
        json+="["+std::to_string(v.x)+","+std::to_string(v.y)+","+std::to_string(v.z)+"]";
    }
    propState=json+"]}";
}
bool Reset(Prop& p,bool allowRoot=false){
    auto t=p.transform.get();
    if(!t)return true;
    auto parent=p.parent.get();
    if(!parent||Invoke(t,g_parent,nullptr)!=(allowRoot&&parent==t?nullptr:parent))return true;
    bool ok=true;
    for(int i=0;i<3;i++){
        auto& f=p.fields[i];
        if(!f.active)continue;
        Vec3 v{};
        if(!Value(t,api.read[i],v)){ok=false;continue;}
        if(Equal(v,f.last,i)&&!GameLine::One(t,api.write[i],&f.original)){ok=false;continue;}
        f.active=false;
    }
    return ok;
}
void ResetProps(int id){
    std::erase_if(props,[&](auto& entry){
        return (!id||entry.first==id)&&Reset(entry.second);
    });
    for(auto stack:{&undo,&redo}){
        for(auto& batch:*stack)std::erase_if(batch,[&](auto& edit){
            return edit.kind>=0&&(!id||edit.id==id)&&!props.contains(edit.id);
        });
        std::erase_if(*stack,[](auto& batch){return batch.empty();});
    }
    propCount=int(props.size());
    Report((id?props.contains(id):!props.empty())?"部分道具未能还原，请重试":"已结束编辑，保留外部修改");
}
bool Adjust(const std::string& cmd,int id,const Vec3* absolute=nullptr,Batch* collect=nullptr,
            const Edit* replay=nullptr,bool reverse=false){
    // The panel sends the ID it displayed. Never apply a queued click to a new selection.
    if(cmd.size()<7||!id||(!absolute&&(selected.size()!=1||!selected.contains(id)))||!entities.contains(id)){
        Report("选择已改变，请重新单选道具");return false;
    }
    auto& e=entities.at(id);
    auto r=e.root.get();
    auto t=Transform(e);
    auto reject=[&](const std::string& why){
        Report("#"+std::to_string(id)+" "+e.name+" · "+why);
    };
    if(!r||!t){reject("目标已失效，请重新选择");return false;}
    if(!findById||!aliveMethod){reject("缺少跨帧对象校验接口");return false;}
    if(e.type!="MeshRenderer"){reject("当前类型 "+e.type+"，请选静态网格");return false;}
    if(e.locked){reject("已锁定，请先解锁");return false;}
    if(e.blocked&&!g_ignoreProtection.load()){reject("名称或父节点受保护");return false;}
    auto category=Classify(t);
    if(category==Kind::Character){reject("角色层级不允许局部编辑");return false;}
    bool known=false;
    if(auto reason=BatchError(e,r,category,known)){reject(reason);return false;}
    int children=0;
    if(!Value(t,g_childCount,children)||children<0){reject("无法读取子节点数量");return false;}
    if(children>16){reject("存在多个子节点，请选择末级部件");return false;}
    for(int i=0;i<children;++i){
        void* args[]={&i};auto child=api.child?Invoke(t,api.child,args):nullptr;
        if(!child||GetName(child)!="GakuSRM.WorldContour"){
            reject("包含子节点 "+(child?GetName(child):std::string("未知"))+"，请选择末级部件");return false;
        }
    }
    auto parent=Invoke(t,g_parent,nullptr);
    if(!parent||!GetId(t)||!GetId(parent)){Report("无法验证父节点");return false;}
    int kind=cmd[4]-'0',axis=cmd[5]-'0',sign=cmd[6]=='+'?1:-1;
    if(kind<0||kind>2||axis<0||axis>2||!api.read[kind]||!api.write[kind]){Report("变换接口不可用");return false;}
    Vec3 before{};
    if(!Value(t,api.read[kind],before)||!Equal(before,before,kind)){Report("读取道具变换失败");return false;}
    auto it=props.find(id);
    if(it!=props.end()&&(it->second.transform.get()!=t||it->second.parent.get()!=parent)){
        Report("道具或父节点已改变，请先结束旧编辑");return false;
    }
    Vec3 next=before;
    float& component=axis==0?next.x:axis==1?next.y:next.z;
    if(replay&&(GetId(t)!=replay->transform||GetId(parent)!=replay->parent||
        !Equal(before,reverse?replay->after:replay->before,kind)))return false;
    if(absolute){
        next=*absolute;
        for(int i=0;i<3;i++){
            float n=Component(next,i);
            if(!std::isfinite(n)||std::abs(n)>100000.f||
               (kind==2&&(std::abs(n)<.001f||std::abs(n)>100.f)))return false;
        }
        if(Equal(before,next,kind))return true;
    }else if(cmd[6]=='='){
        auto end=cmd.data()+cmd.size();
        auto parsed=std::from_chars(cmd.data()+7,end,component);
        if(parsed.ec!=std::errc{}||parsed.ptr!=end||!std::isfinite(component)||std::abs(component)>100000.f){
            reject("无效数值或超出范围");return false;
        }
        if(component==Component(before,axis))return false;
    }else if(kind==2)component*=sign>0?1.05f:1.f/1.05f;
    else component+=sign*(kind==0?.05f:5.f);
    if(!std::isfinite(component)||(kind==2&&(std::abs(component)<.001f||std::abs(component)>100.f))){
        Report("道具缩放超出范围");return false;
    }
    auto [entry,fresh]=props.try_emplace(id,Prop{Root(t),Root(parent)});
    auto& f=entry->second.fields[kind];
    if(f.active&&!Equal(before,f.last,kind)){Report("该属性已被其他控制器修改，请先结束编辑");return false;}
    if(!GameLine::One(t,api.write[kind],&next)){
        if(fresh)props.erase(entry);
        Report("写入道具变换失败");return false;
    }
    if(!f.active)f.original=before;
    f.active=true;f.last=next;
    Vec3 actual{};
    propCount=int(props.size());
    painted=0;ForgetCandidates();
    if(!Value(t,api.read[kind],actual)||!Equal(actual,actual,kind)){
        reject("已尝试写入，但无法回读，请还原后重试");return false;
    }
    f.last=actual;
    if(Component(actual,axis)==Component(before,axis)&&Equal(actual,before,kind)){reject("写入后数值未改变，可能由动画控制");return false;}
    if(!replay){
        Edit edit{id,e.generation,false,false,kind,before,actual,GetId(t),GetId(parent),collect?0:gesture};
        if(collect)collect->push_back(edit);
        else Remember({edit});
    }
    if(collect)return true;
    auto fmt=[](float x){char buf[40];snprintf(buf,sizeof(buf),"%.7g",x);return std::string(buf);};
    Report("#"+std::to_string(id)+" "+std::string(1,"XYZ"[axis])+" "+
           fmt(Component(before,axis))+" → "+fmt(Component(actual,axis)));
    return true;
}
bool ReplayTransform(const Edit& edit,bool reverse){
    auto it=props.find(edit.id);
    if(it==props.end()||!it->second.fields[edit.kind].active)return false;
    auto& value=reverse?edit.before:edit.after;
    return Adjust("prop"+std::to_string(edit.kind)+"0=",edit.id,&value,nullptr,&edit,reverse);
}
void Poll(){
    if(!background&&props.empty())return;
    bool changed=false;
    if(background){
        auto current=Invoke(nullptr,g_cameraMain,nullptr);
        int flags=0,solid=2;
        Color c{};
        if(!current||background->camera.get()!=current){
            if(RestoreBackground()){Report("主相机已切换，结束纯色背景");changed=true;}
        }else if(Value(current,api.flags,flags)&&Value(current,api.color,c)){
            if(flags!=solid)GameLine::One(current,api.setFlags,&solid);
            if(!Same(c,background->applied))GameLine::One(current,api.setColor,&background->applied);
        }
    }
    static uint64_t nextCheck=0;
    auto now=GetTickCount64();
    if(!changed&&now<nextCheck)return;
    nextCheck=now+250;
    if(!props.empty()){
        for(auto& entry:props){
            auto t=entry.second.transform.get(),parent=entry.second.parent.get();
            if(!t||!parent||Invoke(t,g_parent,nullptr)!=parent){entry.second.fields[0].active=entry.second.fields[1].active=entry.second.fields[2].active=false;continue;}
            for(int i=0;i<3;++i){
                auto& field=entry.second.fields[i];Vec3 v{};
                if(field.active&&Value(t,api.read[i],v)&&!Equal(v,field.last,i)){
                    field.active=false;
                    Report("道具 #"+std::to_string(entry.first)+" 已被动画或其他插件改写");
                    changed=true;
                }
            }
        }
        std::erase_if(props,[](auto& entry){
            return std::none_of(std::begin(entry.second.fields),std::end(entry.second.fields),
                [](auto& f){return f.active;});
        });
        if(propCount!=int(props.size())){propCount=int(props.size());changed=true;}
    }
    if(changed){SyncValues();Publish();}
}
void Stop(){RestoreBackground();ResetProps(0);}
}
