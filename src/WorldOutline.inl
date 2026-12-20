#include "Contour3D.inl"
// Only private children, meshes and materials may be changed or destroyed.
namespace WorldLine {
using GameLine::Call;
using GameLine::One;
using GameLine::Upload;
struct Api {
    void *ctor{},*add{},*parent{},*layer{},*filter{},*renderer{},*meshSet{},*materialSet{},
         *materialClass{},*materialCtor{},*shader{},*supported{},*colour{},*shadow{},
         *clear{},*pos{},*tri{},*vec{},*integer{},*dynamic{},*bounds{};
} api;
bool bound=false;
bool Bind(){
    auto cls=[](const char* n){return g_api.classFromName(coreModule,"UnityEngine",n);};
    auto method=[](void* c,const char* n,int count=0){return c?g_api.methodFromName(c,n,count):nullptr;};
    auto go=g_api.gameObjectClass;
    api.ctor=Exact(gameAssembly,go,".ctor",{"String"});
    api.add=Exact(gameAssembly,go,"AddComponent",{"Type"});
    api.parent=Exact(gameAssembly,cls("Transform"),"SetParent",{"Transform","Boolean"});
    api.layer=method(go,"set_layer",1);
    api.filter=cls("MeshFilter");api.renderer=cls("MeshRenderer");
    api.meshSet=method(api.filter,"set_sharedMesh",1);
    api.materialSet=method(cls("Renderer"),"set_sharedMaterial",1);
    api.shadow=method(cls("Renderer"),"set_shadowCastingMode",1);
    api.materialClass=cls("Material");
    api.materialCtor=Exact(gameAssembly,api.materialClass,".ctor",{"Shader"});
    api.shader=Exact(gameAssembly,cls("Shader"),"Find",{"String"});
    api.supported=method(cls("Shader"),"get_isSupported");
    api.colour=method(api.materialClass,"set_color",1);
    api.vec=cls("Vector3");api.integer=baseModule?g_api.classFromName(baseModule,"System","Int32"):nullptr;
    api.clear=method(meshClass,"Clear");api.dynamic=method(meshClass,"MarkDynamic");
    api.pos=method(meshClass,"set_vertices",1);
    if(!api.pos)api.pos=Exact(gameAssembly,meshClass,"SetVertices",{"Vector3[]"});
    api.tri=method(meshClass,"set_triangles",1);
    api.bounds=method(meshClass,"RecalculateBounds");
    bound=findById&&aliveMethod&&allocate&&destroy&&g_api.arrayNew&&g_getTransform&&meshClass&&meshCtor&&
        api.ctor&&api.add&&api.parent&&api.layer&&layerMethod&&api.filter&&api.renderer&&api.meshSet&&
        api.materialSet&&api.materialCtor&&api.shader&&api.colour&&api.vec&&api.integer&&api.clear&&api.pos&&api.tri;
    Log("[Pick] world ready=%d filter=%p mesh=%p material=%p ctor=%p shader=%p color=%p",int(bound),
        api.filter,api.meshSet,api.materialSet,api.materialCtor,api.shader,api.colour);
    return bound;
}
struct Part {
    std::optional<Root> child,mesh,material,renderer,source,baked;
    int rgb=-1,width=0;
    float w=0,h=0;
    size_t points=0;
    Contour3D::Topology topology;
    Contour3D::Strip strip;
    Silhouette::Matrix last{};
    bool uploaded=false,picked=false;
};
std::map<int,Part> parts;
struct Failure {uint64_t until,generation;std::string reason;};
std::map<int,Failure> failed;
void Drop(Part& p){
    if(p.child)if(auto go=p.child->get()){
        bool off=false;One(go,g_api.setActive,&off);One(nullptr,destroy,go);
    }
    for(auto obj:{&p.mesh,&p.material,&p.baked})if(*obj)if(auto o=(*obj)->get())One(nullptr,destroy,o);
}
void Release(){
    for(auto& [id,p]:parts)Drop(p);
    parts.clear();failed.clear();
}
void* Add(void* go,void* cls){
    auto t=g_api.classType(cls);
    if(!t)return nullptr;
    void* a[]={g_api.typeObject(t)};
    return a[0]?Invoke(go,api.add,a):nullptr;
}
bool Tint(void* mat,bool picked){
    int rgb=picked?pickRGB:hoverRGB;
    float c[]={((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1.f};
    return One(mat,api.colour,c);
}
const char* Create(Part& p,void* source,void* parent,bool picked,int pictureLayer=-1){
    auto src=Invoke(source,ownerMethod,nullptr);
    int layer=0;
    if(!src||!Value(src,layerMethod,layer))return "目标图层";
    if(pictureLayer>=0)layer=pictureLayer;
    p.source.emplace(source);
    void* shader=nullptr;
    const char* shaderName=nullptr;
    const char* choices[]={"Universal Render Pipeline/Unlit","Unlit/Color","Sprites/Default"};
    const char* images[]={"Unlit/Texture","Universal Render Pipeline/Unlit","Sprites/Default"};
    for(int i=0;i<3;++i){
        auto name=pictureLayer>=0?images[i]:choices[i];
        void* a[]={g_api.stringNew(name)};
        auto s=a[0]?Invoke(nullptr,api.shader,a):nullptr;
        bool ok=true;
        if(s&&(!api.supported||!Value(s,api.supported,ok)||ok)){shader=s;shaderName=name;break;}
    }
    if(!shader)return "没有可用的无光照着色器";
    auto mat=allocate(api.materialClass);
    if(!mat||!One(mat,api.materialCtor,shader))return "创建材质";
    p.material.emplace(mat);
    if(pictureLayer<0&&!Tint(mat,picked))return "设置颜色";
    p.picked=picked;p.rgb=picked?pickRGB:hoverRGB;
    auto go=allocate(g_api.gameObjectClass);
    auto label=g_api.stringNew(pictureLayer>=0?"GakuSRM.Picture":"GakuSRM.WorldContour");
    if(!go||!label||!One(go,api.ctor,label))return "创建描边节点";
    p.child.emplace(go);
    bool off=false;
    if(!One(go,g_api.setActive,&off)||!One(go,api.layer,&layer))return "设置图层";
    auto tr=Invoke(go,g_getTransform,nullptr);
    void* a[]={parent,&off};
    if(!tr||!Call(tr,api.parent,a))return "绑定实体变换";
    auto filter=Add(go,api.filter);
    auto renderer=Add(go,api.renderer);
    if(!filter||!renderer)return "添加网格组件";
    p.renderer.emplace(renderer);
    int noShadow=0;
    if(api.shadow)One(renderer,api.shadow,&noShadow);
    auto m=allocate(meshClass);
    if(!m||!Call(m,meshCtor))return "创建网格";
    p.mesh.emplace(m);
    if(api.dynamic)Call(m,api.dynamic);
    if(!One(filter,api.meshSet,m)||!One(renderer,api.materialSet,mat))return "绑定网格和材质";
    Log("[Pick] 3D source=%d child=%d renderer=%d shader=%s layer=%d",p.source->id,p.child->id,
        p.renderer->id,shaderName,layer);
    return nullptr;
}
template<class Item> const char* UpdatePart(Part& p,Item& item,View& view){
    auto it=entities.find(item.id);
    if(it==entities.end()||it->second.hidden)return "expired";
    auto& e=it->second;
    auto source=e.root.get();
    if(!source||GetId(source)!=item.id||(p.source&&p.source->get()!=source))return "expired";
    if(item.animated){
        if(!RefreshPose(item.id,item.mesh,view.mask,&p.baked))return "expired";
    }else{
        Update(e,source,view.mask);
        if(!e.visible)return "expired";
    }
    auto go=Invoke(source,ownerMethod,nullptr);
    auto parent=go?Invoke(go,g_getTransform,nullptr):nullptr;
    if(!parent||!Value(parent,transformMatrix,item.mesh.model))return "目标变换";
    if(!p.child)if(auto why=Create(p,source,parent,item.picked))return why;
    auto obj=p.child->get(),m=p.mesh->get(),mat=p.material->get();
    if(!obj||!m||!mat||!p.renderer->get())return "expired";
    int rgb=item.picked?pickRGB:hoverRGB;
    if(p.picked!=item.picked||p.rgb!=rgb){
        if(!Tint(mat,item.picked))return "切换颜色";
        p.picked=item.picked;p.rgb=rgb;
    }
    auto mvp=view.vp*item.mesh.model;
    if(p.uploaded&&p.width==lineWidth&&p.w==view.rect.width&&p.h==view.rect.height&&!item.animated&&!memcmp(&p.last,&mvp,sizeof(mvp))&&
       item.mesh.indices==p.topology.indices&&item.mesh.vertices.size()==p.topology.nv)return nullptr;
    if(!p.strip.Build(p.topology,item.mesh,view.vp,view.rect,lineWidth*.05f))return "轮廓复杂度或投影超限";
    // Every edge has the same four vertices and twelve relative indices.
    // Keep the Unity index buffer while the number of edges stays constant.
    bool resize=!p.uploaded||p.points!=p.strip.vertices.size();
    if(resize&&!Call(m,api.clear))return "重置网格";
    if(p.strip.indices.empty()){p.uploaded=false;return nullptr;}
    if(!Upload(m,api.pos,api.vec,p.strip.vertices)||(resize&&!Upload(m,api.tri,api.integer,p.strip.indices)))return "更新三维轮廓";
    if(api.bounds)Call(m,api.bounds);
    if(!p.uploaded){
        bool on=true;
        if(!One(obj,g_api.setActive,&on))return "显示描边节点";
        Log("[Pick] world geometry id=%d edges=%zu skin=%d",item.id,p.strip.vertices.size()/4,int(item.animated));
    }
    p.uploaded=true;p.last=mvp;p.width=lineWidth;p.points=p.strip.vertices.size();
    p.w=view.rect.width;p.h=view.rect.height;
    return nullptr;
}
template<class Snapshot> void Sync(Snapshot& s){
    if(!s.owner||s.items.empty()||GameLine::blocked){Release();return;}
    if(!bound&&!Bind()){GameLine::Fail("3D 网格或材质接口缺失");return;}
    View v;
    if(!v.Open(s.owner)||!v.canProject){Release();return;}
    std::set<int> live;
    auto now=GetTickCount64();
    size_t skipped=0;
    std::string reason;
    std::erase_if(failed,[&](auto& f){return !entities.contains(f.first)||f.second.until<=now;});
    auto visit=[&](auto& item){
        if(live.size()>=32||!entities.contains(item.id))return;
        auto gen=entities.at(item.id).generation;
        if(auto it=failed.find(item.id);it!=failed.end()&&it->second.generation==gen){
            ++skipped;reason=it->second.reason;return;
        }
        auto& p=parts[item.id];
        if(auto why=UpdatePart(p,item,v)){
            if(strcmp(why,"expired")!=0){
                Log("[Pick] world failed id=%d reason=%s",item.id,why);
                failed[item.id]={now+2000,gen,why};++skipped;reason=why;
            }
            return;
        }
        live.insert(item.id);
    };
    for(bool picked:{true,false})for(auto& item:s.items)if(item.picked==picked){
        visit(item);if(GameLine::blocked)return;
    }
    std::erase_if(parts,[&](auto& pair){
        if(live.contains(pair.first))return false;
        Drop(pair.second);return true;
    });
    size_t count=0;
    for(auto& [id,p]:parts)count+=p.uploaded;
    auto msg="实体描边 · "+std::to_string(count)+" 个网格";
    if(skipped)msg+=" · "+std::to_string(skipped)+" 项待重试，"+reason;
    if(selected.size()>32)msg+=" · 最多同时描边 32 项";
    if(lineInfo!=msg){lineInfo=msg;Publish();}
}
}
