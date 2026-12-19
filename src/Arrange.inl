namespace Arrange {
void* inverse{};
float Snap(float amount,int k){
    float unit=steps[k];
    return unit>0?std::round(amount/unit)*unit:amount;
}
bool Translate(void* t,Vec3& v,int axis,float delta){
    if(worldSpace){
        auto p=Invoke(t,g_parent,nullptr);
        Silhouette::Matrix m{};
        if(!p||!inverse||!Value(p,inverse,m))return false;
        auto a=m.a+axis*4;
        if(!std::isfinite(a[0]+a[1]+a[2])||std::abs(a[0])+std::abs(a[1])+std::abs(a[2])<1e-8f)return false;
        v.x+=a[0]*delta;v.y+=a[1]*delta;v.z+=a[2]*delta;
    }else (axis==0?v.x:axis==1?v.y:v.z)+=delta;
    return true;
}
void Nudge(const std::string& cmd){
    if(cmd.size()!=8||selected.empty()||selected.size()>128){Report("请选择 1 到 128 个道具部件");return;}
    int kind=cmd[5]-'0',axis=cmd[6]-'0';
    if(kind<0||kind>2||axis<0||axis>2||(cmd[7]!='+'&&cmd[7]!='-')||!Studio::api.read[kind])return;
    float amount=(steps[kind]>0?steps[kind]:kind==1?5.f:.05f)*(cmd[7]=='+'?1:-1);
    Batch batch;
    for(int id:selected){
        auto it=entities.find(id);
        if(it==entities.end()||it->second.locked||!it->second.active||it->second.hidden)continue;
        auto t=Studio::Transform(it->second);Vec3 value{};
        if(!t||!Value(t,Studio::api.read[kind],value))continue;
        if(!kind){if(!Translate(t,value,axis,amount))continue;}
        else (axis==0?value.x:axis==1?value.y:value.z)+=amount;
        Studio::Adjust("prop"+cmd.substr(5,2)+"=",id,&value,&batch);
    }
    auto count=batch.size();
    Remember(std::move(batch));
    Report("已调整 "+std::to_string(count)+" / "+std::to_string(selected.size())+" 项，可整批撤销");
}
std::map<int,std::map<int,uint64_t>> branches;
void Tree(){
    branches.clear();treeJson="[";
    std::set<int> emitted;bool limited=false;
    for(auto& [id,e]:entities){
        if(!e.active||(e.type!="MeshRenderer"&&e.type!="SkinnedMeshRenderer"))continue;
        if(treeJson.size()>120000||branches.size()>1500){limited=true;break;}
        auto t=Studio::Transform(e);
        std::vector<std::pair<int,std::string>> chain;
        for(int i=0;t&&i<32;i++){
            int key=GetId(t);if(!key)break;
            branches[key][id]=e.generation;
            chain.emplace_back(key,emitted.contains(key)?std::string{}:GetName(t));t=Invoke(t,g_parent,nullptr);
        }
        int parent=t?GetId(t):0;
        for(auto it=chain.rbegin();it!=chain.rend();++it){
            auto& [key,name]=*it;
            if(emitted.insert(key).second){
                if(treeJson.size()>1)treeJson+=",";
                treeJson+="["+std::to_string(key)+","+std::to_string(parent)+",\""+JsonEscape(name)+"\"]";
            }
            parent=key;
        }
    }
    treeJson+="]";
    Report("层级快照 · "+std::to_string(emitted.size())+(limited?" 个节点，已达到显示上限":" 个节点，换场后请刷新"));
}
void Select(int target){
    auto it=branches.find(target);
    if(it==branches.end())return;
    std::set<int> next;
    for(auto& [id,gen]:it->second){
        auto entry=entities.find(id);
        if(entry==entities.end()||entry->second.generation!=gen||entry->second.locked)continue;
        auto t=Studio::Transform(entry->second);
        for(int i=0;t&&i<32;i++,t=Invoke(t,g_parent,nullptr))if(GetId(t)==target){next.insert(id);break;}
    }
    if(next.empty()){Report("节点已失效或已锁定，请刷新层级");return;}
    selected=std::move(next);ForgetCandidates();hover=0;painted=0;
    Report("层级已选 "+std::to_string(selected.size())+" 项");
}
}
