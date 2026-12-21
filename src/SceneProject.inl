// P1;sourcePath:pose;...|optional L1 layout. No runtime IDs are persisted.
namespace Project {
struct Preset {
    int hold=1,relative=0,ink=-1,mask[3]{};
    Vec3 v[3]{};
};
bool Parse(std::string_view data,Preset& p){
    auto pos=data.data(),end=pos+data.size();
    auto take=[&](auto& x){
        auto r=std::from_chars(pos,end,x);
        if(r.ec!=std::errc{}||r.ptr==end||*r.ptr!=','||!std::isfinite(x))return false;
        pos=r.ptr+1;return true;
    };
    if(data.size()>300||!take(p.hold)||unsigned(p.hold)>1||!take(p.relative)||unsigned(p.relative)>1||
       !take(p.ink)||p.ink< -1||p.ink>201)return false;
    for(int k=0;k<3;++k){
        auto& v=p.v[k];
        if(!take(p.mask[k])||unsigned(p.mask[k])>7||!take(v.x)||!take(v.y)||!take(v.z))return false;
        for(float n:{v.x,v.y,v.z})if(std::abs(n)>10000)return false;
        if(k==2&&p.mask[k]&&(p.mask[k]!=7||v.x<=0||v.x!=v.y||v.x!=v.z))return false;
    }
    return pos==end;
}
std::string Encode(int root,Actors::Pose& p){
    int ink=-1;
    if(auto it=Ink::edits.find(root);it!=Ink::edits.end()&&Ink::Count(it->second))
        ink=it->second.percent+(it->second.automatic?101:0);
    std::string s=std::to_string(p.hold)+","+std::to_string(p.relative)+","+std::to_string(ink)+",";
    for(int k=0;k<3;++k){
        auto v=p.relative||k==2?p.offset[k]:p.fields[k].last;
        if(k==2)v.y=v.z=v.x;
        s+=std::to_string(p.axes[k])+","+std::to_string(v.x)+","+std::to_string(v.y)+","+std::to_string(v.z)+",";
    }
    Preset check;
    return Parse(s,check)?s:"";
}
bool Apply(const Preset& saved){
    auto t=Actors::Current();if(!t)return false;
    auto& pose=Actors::poses.at(Actors::rootId);
    Vec3 next[3]{},old[3]{};
    for(int k=0;k<3;++k){
        if(!saved.mask[k])continue;
        if(!Studio::api.read[k]||!Value(t,Studio::api.read[k],old[k]))return false;
        next[k]=old[k];
        for(int i=0;i<3;++i)if(saved.mask[k]&(1<<i)){
            float base=Actors::Axis(old[k],i);
            auto& f=pose.fields[k];
            if((pose.axes[k]&(1<<i))&&Actors::Same(base,Actors::Axis(f.last,i),k))base=Actors::Axis(f.original,i);
            auto value=saved.v[k];float n=Actors::Axis(value,i);
            Actors::Axis(next[k],i)=k==2?base*n:saved.relative?base+n:n;
        }
        if(!Actors::Valid(next[k],k))return false;
    }
    auto previous=pose;
    Actors::Configure(saved.hold,saved.relative);
    for(int k=0;k<3;++k)if(saved.mask[k]&&!Actors::Apply(t,pose,k,next[k],saved.mask[k])){
        for(int j=0;j<k;++j)if(saved.mask[j])Actors::Apply(t,pose,j,old[j],saved.mask[j]);
        pose=previous;Actors::Configure(pose.hold,pose.relative);return false;
    }
    Actors::Count();
    if(saved.ink<0)return Ink::Clear(Actors::rootId);
    Ink::Command(actorTarget,"ink:"+std::to_string(saved.ink));
    auto it=Ink::edits.find(Actors::rootId);
    return it!=Ink::edits.end()&&Ink::Count(it->second)&&it->second.percent+(it->second.automatic?101:0)==saved.ink;
}
void Save(int token,bool single){
    saveToken=token;savedPaths.clear();
    if(single){
        if(Actors::Current())savedPaths=Encode(Actors::rootId,Actors::poses.at(Actors::rootId));
        Report(savedPaths.empty()?"请先绑定有效角色":"已读取角色预设");return;
    }
    Studio::SaveLayout(token);
    if(savedPaths.empty()&&status.find("60 KB")!=std::string::npos)return;
    auto layout=std::move(savedPaths);savedPaths.clear();
    auto paths=Studio::IndexLayout();
    std::map<int,std::string> byId;
    for(auto& [path,id]:paths)if(id)byId[id]=path;
    std::string data="P1;";int count=0,skipped=0;
    for(auto& [key,p]:Actors::poses){
        if(!p.edited()&&!Ink::edits.contains(key))continue;
        auto text=Encode(key,p);
        if(text.empty()||!Actors::Resolve(p)||!byId.contains(p.source)){++skipped;continue;}
        data+=byId.at(p.source)+":"+text+";";++count;
    }
    data+="|"+layout;
    if(count>32||data.size()>60000){Report("工程超过 32 名角色或 60 KB，未保存");return;}
    if(!count&&layout.empty()){Report("没有可保存的唯一对象或调整");return;}
    savedPaths=std::move(data);
    Report("工程读取完成 · 角色 "+std::to_string(count)+"，跳过 "+std::to_string(skipped));
}
void Load(const std::string& s,int mask){
    auto split=s.find('|');
    if(!s.starts_with("P1;")||split==std::string::npos||s.size()>60000)return Report("工程格式无效");
    auto layout=s.substr(split+1);
    std::map<std::string,Studio::LayoutItem> records;int rgb=-1;
    if(!layout.empty()&&!Studio::ParseLayout(layout,rgb,records))return Report("工程布局无效");
    std::map<std::string,Preset> rows;
    for(size_t pos=3;pos<split;){
        auto end=s.find(';',pos),colon=s.find(':',pos);
        if(end>=split||colon>=end||colon==pos||(colon-pos)%2)return Report("角色路径无效");
        auto path=s.substr(pos,colon-pos);
        if(path.find_first_not_of("0123456789abcdef")!=std::string::npos||rows.contains(path)||rows.size()>=32||
           !Parse(std::string_view(s).substr(colon+1,end-colon-1),rows[path]))return Report("角色预设无效");
        pos=end+1;
    }
    auto index=Studio::IndexLayout();
    auto before=selected;int anchor=Actors::anchor,root=Actors::rootId,done=0;
    std::set<int> used;
    for(auto& [path,p]:rows){
        auto it=index.find(path);
        if(it==index.end()||!it->second)continue;
        selected={it->second};Actors::Arm(it->second);
        if(Actors::Current()&&used.insert(Actors::rootId).second&&Apply(p))++done;
    }
    selected=before;
    if(!rows.empty()){
        Actors::Disarm();actorChoices="[]";actorSource=0;
        if(anchor&&before.contains(anchor))Actors::Arm(anchor,root);
    }
    std::string result;
    if(!layout.empty()){Studio::LoadLayout(layout,mask);result=status+" · ";}
    Report(result+"角色应用 "+std::to_string(done)+" / "+std::to_string(rows.size()));
}
bool Member(Entity& e,void* root){
    if(!root||!e.active||(e.type!="MeshRenderer"&&e.type!="SkinnedMeshRenderer"))return false;
    auto t=Studio::Transform(e);
    for(int i=0;t&&i<28;++i,t=Invoke(t,g_parent,nullptr))if(t==root)return true;
    return false;
}
std::map<int,uint64_t> members;
int owner=0;
void Parts(){
    members.clear();owner=Actors::rootId;
    auto root=Actors::Current();if(!root)return;
    for(auto& [id,e]:entities)if(Member(e,root)&&members.size()<128)members[id]=e.generation;
}
std::string State(){
    std::string out="[";
    if(owner&&owner==Actors::rootId)for(auto& [id,gen]:members){
        auto it=entities.find(id);if(it==entities.end()||it->second.generation!=gen)continue;
        auto& e=it->second;
        if(out.size()>1)out+=",";
        out+="["+std::to_string(id)+",\""+JsonEscape(e.name)+"\","+std::to_string(e.hidden)+","+std::to_string(e.locked||(!e.enabled&&!e.hidden))+"]";
    }
    return out+"]";
}
void Toggle(int id,bool show,int mask){
    auto it=entities.find(id);
    if(owner!=Actors::rootId||!members.contains(id)||it==entities.end()||it->second.generation!=members.at(id)||
       !Member(it->second,Actors::Current())||it->second.locked||it->second.hidden!=show||!Change(it->second,show,mask)){
        Report("部件变化、锁定或受保护，未修改");return;
    }
    Remember(Batch{{id,it->second.generation,!show}});Report(show?"已恢复部件":"已隐藏部件");
}
void Place(const std::string& cmd){
    // place:<world axis>:<floor height or center interval>:<selection IDs>
    if(cmd.size()<11||cmd[7]!=':'||selected.empty()||selected.size()>128)return Report("请先选择道具");
    int axis=cmd[6]-'0';float n=0;
    auto end=cmd.data()+cmd.size();auto r=std::from_chars(cmd.data()+8,end,n);
    if(axis<0||axis>2||r.ec!=std::errc{}||r.ptr==end||*r.ptr!=':'||!std::isfinite(n)||std::abs(n)>10000||
       (axis!=1&&(n<=0||selected.size()<2)))return Report("请检查高度、间距及选择数量");
    std::string ids;for(int id:selected)ids+=std::to_string(id)+",";
    if(ids!=r.ptr+1)return Report("选择已变化，请重试");
    std::vector<std::pair<float,int>> list;
    for(int id:selected){
        auto it=entities.find(id);if(it==entities.end())continue;
        auto& e=it->second;auto obj=e.root.get();Bounds b{};
        if(!obj||e.hidden||e.locked||!e.active||e.type!="MeshRenderer"||!boundsMethod||!Value(obj,boundsMethod,b))continue;
        float v=axis==1?b.center.y-b.extents.y:axis==0?b.center.x:b.center.z;
        if(std::isfinite(v))list.emplace_back(v,id);
    }
    std::sort(list.begin(),list.end());
    Batch batch;
    for(size_t i=0;i<list.size();++i){
        auto [v,id]=list[i];auto t=Studio::Transform(entities.at(id));Vec3 local{};
        float delta=(axis==1?n:list.front().first+float(i)*n)-v;
        if(!t||!Studio::api.read[0]||!Value(t,Studio::api.read[0],local)||std::abs(delta)<.00001f)continue;
        if(Arrange::Translate(t,local,axis,delta,true))Studio::Adjust("prop00=",id,&local,&batch);
    }
    auto count=batch.size();Remember(std::move(batch));
    Report("已移动 "+std::to_string(count)+" / "+std::to_string(selected.size())+" 件 · 未移动项已对齐或不可编辑");
}
}
