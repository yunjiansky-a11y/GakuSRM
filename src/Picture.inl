#include "PictureData.inl"
namespace Picture {
std::mutex guard;
Transfer transfer;
bool Receive(int key,int offset,const std::string& data){
    std::lock_guard lock(guard);return transfer.Append(key,offset,data);
}
struct Panel {
    WorldLine::Part part;
    std::optional<Root> texture;
    ~Panel(){WorldLine::Drop(part);if(texture)if(auto t=texture->get())GameLine::One(nullptr,destroy,t);}
};
std::unique_ptr<Panel> active;
void *texClass{},*ctor{},*setPixels{},*apply{},*mainTex{},*uv{},*vec2{},*color32{};
void Bind(){
    auto cls=[](const char* name){return g_api.classFromName(coreModule,"UnityEngine",name);};
    auto method=[](void* c,const char* n,int argc){return c?g_api.methodFromName(c,n,argc):nullptr;};
    texClass=cls("Texture2D");vec2=cls("Vector2");color32=cls("Color32");
    ctor=Exact(gameAssembly,texClass,".ctor",{"Int32","Int32"});
    setPixels=method(texClass,"SetPixels32",1);
    apply=method(texClass,"Apply",0);
    mainTex=method(cls("Material"),"set_mainTexture",1);
    uv=method(meshClass,"set_uv",1);
}
bool Fit(Panel& panel,void* camera){
    Silhouette::Matrix proj{},view{},world{},inverse{};
    auto go=Invoke(camera,ownerMethod,nullptr);
    auto parent=go?Invoke(go,g_getTransform,nullptr):nullptr;
    auto& part=panel.part;
    if(!parent||!Value(camera,projection,proj))return false;
    if(part.uploaded&&!memcmp(&proj,&part.last,sizeof(proj)))return true;
    if(!Value(camera,viewMatrix,view)||!Value(parent,transformMatrix,world)||
       !Contour3D::Inverse(proj*(view*world),inverse))return false;
    float farClip=0;
    if(!Value(camera,farMethod,farClip)||!std::isfinite(farClip)||farClip<=1)return false;
    auto center=proj.mul({0,0,-std::min(farClip*.85f,100.f),1});
    if(!Silhouette::Finite(center)||center.w<=0)return false;
    std::vector<Vec3> positions;
    for(auto xy:{std::pair{-1,-1},{1,-1},{1,1},{-1,1}}){
        auto v=inverse.mul({xy.first*1.002f,xy.second*1.002f,center.z/center.w,1});
        if(!Silhouette::Finite(v)||std::abs(v.w)<1e-7f)return false;
        positions.push_back({v.x/v.w,v.y/v.w,v.z/v.w});
    }
    auto mesh=part.mesh->get();auto& a=WorldLine::api;
    if(!mesh||!GameLine::Upload(mesh,a.pos,a.vec,positions))return false;
    if(!part.uploaded){
        struct UV {float u,v;};
        const std::vector<UV> coords{{0,0},{1,0},{1,1},{0,1}};
        const std::vector<int> indices{0,1,2,0,2,3,2,1,0,3,2,0};
        if(!GameLine::Upload(mesh,uv,vec2,coords)||!GameLine::Upload(mesh,a.tri,a.integer,indices))return false;
    }
    if(a.bounds)GameLine::Call(mesh,a.bounds);
    part.uploaded=true;part.last=proj;return true;
}
void Show(int key){
    std::vector<uint32_t> pixels;
    {std::lock_guard lock(guard);if(!transfer.Take(key,pixels)){Report("图片传输不完整，请重试");return;}}
    if(!ctor||!setPixels||!apply||!mainTex||!uv||!vec2||!color32||
       (!WorldLine::bound&&!WorldLine::Bind())){Report("游戏缺少纹理、UV 或网格接口，未改变场景");return;}
    auto camera=Invoke(nullptr,g_cameraMain,nullptr);int mask=0;
    if(!camera||!GetId(camera)||!Value(camera,maskMethod,mask)||!mask){Report("没有可用的主相机");return;}
    auto go=Invoke(camera,ownerMethod,nullptr);auto tr=go?Invoke(go,g_getTransform,nullptr):nullptr;
    if(!tr){Report("无法获取相机节点");return;}
    int layer=0;
    while(layer<31&&!(unsigned(mask)&(1u<<layer)))++layer;
    for(auto& [id,e]:entities)if(e.enabled&&e.active&&e.type=="SkinnedMeshRenderer"){
        auto r=e.root.get();auto o=r?Invoke(r,ownerMethod,nullptr):nullptr;int l=0;
        if(o&&Value(o,layerMethod,l)&&unsigned(l)<32&&(unsigned(mask)&(1u<<l))){layer=l;break;}
    }
    auto candidate=std::make_unique<Panel>();
    if(auto failure=WorldLine::Create(candidate->part,camera,tr,false,layer)){
        Report(std::string("图片背景失败 · ")+failure);return;
    }
    auto tex=allocate(texClass);
    int w=width,h=height;void* args[]={&w,&h};
    if(!tex||!GameLine::Call(tex,ctor,args)){Report("无法创建图片纹理");return;}
    candidate->texture.emplace(tex);
    auto mat=candidate->part.material->get(),node=candidate->part.child->get();
    if(!mat||!node||!GameLine::Upload(tex,setPixels,color32,pixels)||!GameLine::Call(tex,apply)||
       !GameLine::One(mat,mainTex,tex)||!Fit(*candidate,camera)){Report("图片纹理上传或相机投影失败");return;}
    bool on=true;
    if(!GameLine::One(node,g_api.setActive,&on)){Report("无法启用背景节点");return;}
    if(!Studio::Photo("photoKeep",mask,0))return;
    active=std::move(candidate);Report("图片背景已启用 · 1280 × 720");
}
void Poll(){
    if(!active)return;
    auto camera=active->part.source->get();
    if(!camera||!backgroundOn||!active->part.child->get()||!Fit(*active,camera)){
        active.reset();
        if(backgroundOn){
            Studio::RestoreBackground();
            Report("背景节点或投影已失效，已请求恢复场景");Publish();
        }
    }
}
}
