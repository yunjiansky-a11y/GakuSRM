// Create bare siblings. Only the private GameObject is owned by SRM.
namespace Copies {
struct Item {Root node,renderer,source;std::string key;};
std::map<int,Item> owned;
void *materials{},*setMaterials{},*shared{},*subMeshes{};
std::string lastFailure;
uint64_t serialNo=0;
void Drop(Item& item){
    if(auto go=item.node.get()){
        bool off=false;
        GameLine::One(go,g_api.setActive,&off);
        GameLine::One(nullptr,destroy,go);
    }
}
void Prune(bool all=false){
    std::erase_if(owned,[&](auto& pair){
        auto& item=pair.second;
        if(!all&&item.source.get()&&item.renderer.get()&&item.node.get())return false;
        auto it=entities.find(pair.first);
        if(it!=entities.end()&&it->second.root.get()==item.renderer.get()){
            selected.erase(pair.first);entities.erase(it);Studio::props.erase(pair.first);
            propCount=int(Studio::props.size());ForgetCandidates();hover=0;painted=0;
        }
        Drop(item);return true;
    });
}
std::string Key(int id){
    auto it=owned.find(id);
    return it==owned.end()?std::string{}:it->second.key;
}
int Make(int id,const std::string& key,const Vec3* pose,int mask){
    lastFailure.clear();
    auto reject=[&](const char* why){
        lastFailure=why;
        Log("[Pick] duplicate id=%d failed: %s",id,why);
        return 0;
    };
    if(owned.size()>=64)return reject("已达到 64 个副本上限");
    if(!findById||!aliveMethod||!allocate||!destroy||!componentMethod||!filterType||
       !meshMethod||!g_api.setActive||!g_api.stringNew)return reject("缺少对象或网格组件接口");
    auto it=entities.find(id);
    if(it==entities.end())return reject("原件已离场");
    auto& e=it->second;
    if(e.type!="MeshRenderer"||e.locked||e.blocked||!e.active||e.privateCopy)
        return reject("请选择未锁定、未受保护的静态网格原件");
    auto src=e.root.get();auto t=Studio::Transform(e);
    if(!src||!t)return reject("原件或变换已失效");
    if(!Surface::ResolvePending(id))return reject("原件材质尚未确认");
    auto category=Studio::Classify(t);
    if(category==Studio::Kind::Character||category==Studio::Kind::Interface)return reject("无法复制角色或界面层级");
    bool known=false;
    if(auto reason=Studio::BatchError(e,src,category,known))return reject(reason);
    auto parent=Invoke(t,g_parent,nullptr);
    auto from=Invoke(src,ownerMethod,nullptr);
    int layer=0;
    if(!parent||!from||!Value(from,layerMethod,layer))return reject("无法读取原件父节点或图层");
    Vec3 values[3]{};
    for(int k=0;k<3;k++){
        if(!Studio::api.write[k]||!Studio::api.read[k])return reject("缺少局部变换接口");
        if(pose)values[k]=pose[k];
        else if(!Value(t,Studio::api.read[k],values[k])||!Studio::Equal(values[k],values[k],k))return reject("无法读取原件局部变换");
    }
    if(!pose)values[0].x+=.25f;
    void* args[]={filterType};
    auto filter=Invoke(from,componentMethod,args);
    auto mesh=filter?Invoke(filter,meshMethod,nullptr):nullptr;
    if(!mesh)return reject("MeshFilter 没有可用的共享网格");
    if(!known){
        auto name=GetName(mesh);
        for(char& c:name)if(c>='A'&&c<='Z')c+=32;
        if(name.find("combined mesh")!=std::string::npos||name.find("staticbatch")!=std::string::npos)
            return reject("网格名称显示为合并网格");
        Silhouette::Matrix a{},b{};
        if(rendererMatrix&&transformMatrix&&Value(src,rendererMatrix,a)&&Value(t,transformMatrix,b)){
            for(int i=0;i<16;i++){
                float diff=std::abs(a.a[i]-b.a[i]);
                if(!std::isfinite(diff)||diff>.001f*(1.f+std::abs(b.a[i])))
                    return reject("渲染矩阵与节点不一致，可能是合批网格");
            }
        }
        Log("[Pick] copy fallback id=%d name=%s mesh=%s",id,e.name.c_str(),name.c_str());
    }
    if(!WorldLine::bound)WorldLine::Bind();
    auto& a=WorldLine::api;
    if(!a.ctor||!a.add||!a.layer||!a.parent||!a.filter||!a.renderer||!a.meshSet)
        return reject("缺少创建网格节点的接口");
    auto mats=materials&&setMaterials?Invoke(src,materials,nullptr):nullptr;
    void* materialSetter=setMaterials;
    if(!mats||!g_api.arrayLength||!g_api.arrayLength(mats)){
        int count=0;
        if(!shared||!a.materialSet||!subMeshes||!Value(mesh,subMeshes,count)||count!=1)
            return reject("无法读取共享材质数组，且未确认单子网格");
        mats=Invoke(src,shared,nullptr);
        materialSetter=a.materialSet;
        if(!mats)return reject("无法读取单个共享材质");
    }
    auto name="GakuSRM.Copy_"+std::to_string(++serialNo);
    auto label=g_api.stringNew(name.c_str());
    auto node=allocate(g_api.gameObjectClass);
    if(!node||!label||!GameLine::One(node,a.ctor,label))return reject("创建副本节点失败");
    bool off=false,on=true;
    auto fail=[&](const char* why){GameLine::One(node,g_api.setActive,&off);GameLine::One(nullptr,destroy,node);return reject(why);};
    if(!GetId(node)||!GameLine::One(node,g_api.setActive,&off)||!GameLine::One(node,a.layer,&layer))return fail("设置副本图层失败");
    auto tr=Invoke(node,g_getTransform,nullptr);
    void* bind[]={parent,&off};
    if(!tr||!GameLine::Call(tr,a.parent,bind)||Invoke(tr,g_parent,nullptr)!=parent)return fail("绑定副本父节点失败");
    for(int k=0;k<3;k++)if(!GameLine::One(tr,Studio::api.write[k],&values[k]))return fail("写入副本变换失败");
    auto mf=WorldLine::Add(node,a.filter),r=WorldLine::Add(node,a.renderer);
    if(!mf||!r||!GameLine::One(mf,a.meshSet,mesh))return fail("绑定副本网格失败");
    if(!GameLine::One(r,materialSetter,mats))return fail("写入副本材质失败");
    // The temporary tint material must never become a dependency of a copy.
    if(auto tint=Surface::changes.find(id);tint!=Surface::changes.end()){
        auto original=tint->second.original.get();
        void *sourceSlot=nullptr,*copySlot=nullptr;
        if(tint->second.renderer.get()!=src||!Surface::ReadSlot(src,sourceSlot)||
           !sourceSlot||sourceSlot!=tint->second.instance.get()||!original||
           !GameLine::One(r,Surface::set,original)||!Surface::ReadSlot(r,copySlot)||copySlot!=original)
            return fail("无法确认副本已分离原件的临时材质");
    }
    if(!GameLine::One(node,g_api.setActive,&on))return fail("启用副本失败");
    int rid=GetId(r);
    if(!rid||entities.contains(rid)||owned.contains(rid))return fail("无法验证副本实例 ID");
    auto [entry,created]=entities.try_emplace(rid,r);
    auto& copy=entry->second;
    copy.privateCopy=true;copy.name=name;copy.type="MeshRenderer";copy.parent=e.parent;copy.label="副本 · "+e.name;
    Update(copy,r,mask);
    if(!copy.active||!copy.enabled){entities.erase(entry);return fail("副本渲染器未启用");}
    owned.emplace(rid,Item{Root(node),Root(r),Root(src),key});
    return rid;
}
void Duplicate(int target,int mask){
    if(!target||selected.size()!=1||!selected.contains(target)||!entities.contains(target)){
        Report("请单选一个可见静态网格");return;
    }
    if(owned.size()>=64){Report("已达到 64 个副本上限，请先移除不需要的副本");return;}
    auto& e=entities.at(target);
    if(e.blocked||e.locked){Report("锁定或受保护的对象不能复制");return;}
    if(!e.enabled||e.hidden||owned.contains(target)){Report("请选择原道具的可见网格");return;}
    std::unordered_map<int,std::string> names;
    auto path=PathKey(e,names);
    bool unique=!path.empty();
    for(auto& [id,other]:entities)if(id!=target&&other.type==e.type&&PathKey(other,names)==path){unique=false;break;}
    std::string key;
    if(unique){
        do{key="C"+std::to_string(++serialNo)+"-"+path;}
        while(std::any_of(owned.begin(),owned.end(),[&](auto& v){return v.second.key==key;}));
    }
    int rid=Make(target,key,nullptr,mask);
    if(!rid){Report("复制失败 · "+e.name+" · "+lastFailure);return;}
    selected={rid};ForgetCandidates();hover=0;painted=0;
    Remember({{rid,entities.at(rid).generation,false}});
    Report(unique?"已复制，沿父节点 X 偏移 0.25，已选中副本":"已复制，原件路径不唯一，此副本无法存入布局");
}
void Remove(int target){
    auto it=owned.find(target);
    if(it==owned.end()||!selected.contains(target)||!entities.contains(target)||entities.at(target).locked||
       !it->second.renderer.get()||it->second.renderer.get()!=entities.at(target).root.get()){
        Report("请选中未锁定的 SRM 副本");return;
    }
    Surface::Reset(target);Drop(it->second);owned.erase(it);Studio::props.erase(target);propCount=int(Studio::props.size());
    selected.erase(target);entities.erase(target);ForgetCandidates();hover=0;painted=0;
    Report("已移除副本，原件保持不变");
}
}
