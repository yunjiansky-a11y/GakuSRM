namespace Handles {
struct Axis {float x{},y{},pixels{},perspective{};};
struct Frame {int x{},y{};Axis axes[3]{};};
// Project the pivot and the differential of each axis through the active viewport.
bool ProjectAxes(const Silhouette::Matrix& vp,const Silhouette::Matrix& model,
                 const Silhouette::Matrix& basis,Silhouette::Viewport rect,Frame& f){
    auto p=vp.mul({model.a[12],model.a[13],model.a[14],1});
    if(!Silhouette::Finite(p)||p.w<.0001f||std::abs(p.z)>p.w||std::abs(p.x)>p.w||std::abs(p.y)>p.w)return false;
    f={};
    f.x=int(std::round(rect.left+(1+p.x/p.w)*.5f*rect.width));
    f.y=int(std::round(rect.top+(1-p.y/p.w)*.5f*rect.height));
    auto m=vp*basis;
    for(int i=0;i<3;i++){
        auto a=&m.a[i*4];
        float x=(a[0]-p.x/p.w*a[3])*.5f*rect.width/p.w;
        float y=(p.y/p.w*a[3]-a[1])*.5f*rect.height/p.w;
        float len=std::hypot(x,y);
        if(std::isfinite(len)&&len>.01f)f.axes[i]={x/len,y/len,len,a[3]/p.w};
    }
    return true;
}
int HitAxis(const Frame& f,int x,int y){
    float best=10;int hit=-1;
    for(int i=0;i<3;i++){
        auto a=f.axes[i];if(!a.pixels)continue;
        float dx=x-f.x,dy=y-f.y;
        float d=std::clamp(dx*a.x+dy*a.y,22.f,85.f);
        float dist=std::hypot(dx-d*a.x,dy-d*a.y);
        if(dist<best){best=dist;hit=i;}
    }
    return hit;
}
float Delta(Axis a,float dx,float dy,int kind,bool fine){
    float pixels=(a.x*dx+a.y*dy)*(fine?.1f:1.f);
    if(kind)return pixels*(kind==1?.5f:.01f);
    float denom=a.pixels-a.perspective*pixels;
    return denom>a.pixels*.05f?pixels/denom:0.f;
}
}
