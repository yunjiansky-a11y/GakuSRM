// A camera child textured quad; no edits to the game's skybox or scene materials.
namespace Board {
using GameLine::Call;
using GameLine::One;
using GameLine::Upload;
using Editor::Class;
using Editor::Method;
WorldLine::Part part;
std::optional<Root> texture,camera;
std::vector<unsigned char> pixels;
int w=0,h=0;
void Clear(){
    WorldLine::Drop(part);part={};
    if(texture)Editor::Dispose(texture->get());
    texture.reset();camera.reset();pixels.clear();w=h=0;
}
bool Build(){
    if(w<1||h<1||pixels.size()!=size_t(w)*h*4||!g_byteClass||!g_api.arrayNew)return false;
    auto cam=Invoke(nullptr,g_cameraMain,nullptr);
    if(!cam||(!WorldLine::bound&&!WorldLine::Bind()))return false;
    auto& a=WorldLine::api;
    auto tex=Class("Texture2D");
    auto ctor=Exact(gameAssembly,tex,".ctor",{"Int32","Int32","TextureFormat","Boolean"});
    auto raw=Exact(gameAssembly,tex,"LoadRawTextureData",{"Byte[]"});
    auto apply=Method(tex,"Apply");
    auto mainTex=Method(a.materialClass,"set_mainTexture",1);
    auto uv=Method(meshClass,"set_uv",1);
    auto vec2=Class("Vector2");
    auto getTr=Method(Class("Component"),"get_transform");
    auto project=Exact(gameAssembly,g_cameraClass,"ViewportToWorldPoint",{"Vector3"});
    auto local=Exact(gameAssembly,g_transformClass,"InverseTransformPoint",{"Vector3"});
    if(!ctor||!raw||!apply||!mainTex||!uv||!vec2||!project||!local||!getTr)return false;
    auto parent=Invoke(cam,getTr,nullptr);
    int mask=0,layer=0;float z=0;
    if(!parent||!Value(cam,maskMethod,mask)||!mask||!Value(cam,farMethod,z)||!(z>0))return false;
    while(!(unsigned(mask)&(1u<<layer)))++layer;
    void* shaderArg[]={g_api.stringNew("Unlit/Texture")};
    auto shader=Invoke(nullptr,a.shader,shaderArg);
    if(!shader)return false;
    int rgba=4;bool off=false,on=true;
    void* args[]={&w,&h,&rgba,&off};
    auto image=allocate(tex);
    if(!image||!Call(image,ctor,args))return false;
    texture.emplace(image);
    auto data=g_api.arrayNew(g_byteClass,pixels.size());
    if(!data)return false;
    memcpy(static_cast<char*>(data)+32,pixels.data(),pixels.size());
    if(!One(image,raw,data)||!Call(image,apply))return false;
    auto mat=allocate(a.materialClass);
    if(!mat||!One(mat,a.materialCtor,shader))return false;
    part.material.emplace(mat);
    if(!One(mat,mainTex,image))return false;
    auto go=allocate(g_api.gameObjectClass);
    if(!go||!One(go,a.ctor,g_api.stringNew("GakuSRM.Backdrop")))return false;
    part.child.emplace(go);
    if(!One(go,g_api.setActive,&off)||!One(go,a.layer,&layer))return false;
    auto tr=Invoke(go,g_getTransform,nullptr);void* bind[]={parent,&off};
    if(!tr||!Call(tr,a.parent,bind))return false;
    auto filter=WorldLine::Add(go,a.filter),renderer=WorldLine::Add(go,a.renderer);
    if(!filter||!renderer)return false;
    int none=0;if(a.shadow)One(renderer,a.shadow,&none);
    auto mesh=allocate(meshClass);
    if(!mesh||!Call(mesh,meshCtor))return false;
    part.mesh.emplace(mesh);
    struct UV{float x,y;};
    std::vector<UV> coords{{0,0},{0,1},{1,1},{1,0}};
    std::vector<Vec3> corners;
    for(auto c:coords){
        Vec3 p{c.x,c.y,z*.98f},world{},v{};
        void* x[]={&p};void* y[]={&world};
        if(!Value(cam,project,world,x)||!Value(parent,local,v,y))return false;
        corners.push_back(v);
    }
    std::vector<int> indices{0,1,2,0,2,3};
    if(!Upload(mesh,a.pos,a.vec,corners)||!Upload(mesh,uv,vec2,coords)||
       !Upload(mesh,a.tri,a.integer,indices)||!Call(mesh,a.bounds)||
       !One(filter,a.meshSet,mesh)||!One(renderer,a.materialSet,mat)||!One(go,g_api.setActive,&on))return false;
    camera.emplace(cam);pixels.clear();return true;
}
bool Handle(const std::string& cmd,int target){
    if(cmd=="boardOff"){Clear();Report("已移除背景板");return true;}
    if(cmd=="boardStart"){
        Clear();if(target>0){w=target/4096;h=target%4096;}
        if(w>1920||h>1920||w*h>2073600)Clear();
        return true;
    }
    if(cmd.starts_with("rgba:")){
        if(!w||target<0||size_t(target)!=pixels.size()||(cmd.size()-5)%2||
           (cmd.size()-5)/2+pixels.size()>size_t(w)*h*4){pixels.clear();w=0;return true;}
        for(size_t i=5;i<cmd.size();i+=2){
            unsigned n=0;auto r=std::from_chars(cmd.data()+i,cmd.data()+i+2,n,16);
            if(r.ptr!=cmd.data()+i+2){pixels.clear();w=0;break;}
            pixels.push_back((unsigned char)n);
        }
        return true;
    }
    if(cmd!="boardFinish")return false;
    if(Build())Report("背景板已创建，前景遮挡时请先清场");
    else {Clear();Report("背景板失败，请检查相机、纹理接口、数据传输与 Unlit/Texture");}
    return true;
}
}
