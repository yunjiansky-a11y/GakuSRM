// All geometry is in native memory. Unity Matrix4x4 stores columns consecutively.
namespace Silhouette {
struct V4 { float x,y,z,w; };
struct Matrix {
    float a[16]{};
    V4 mul(V4 v) const {
        auto row=[&](int i){return a[i]*v.x+a[i+4]*v.y+a[i+8]*v.z+a[i+12]*v.w;};
        return {row(0),row(1),row(2),row(3)};
    }
    Matrix operator*(const Matrix& b) const {
        Matrix m;
        for(int i=0;i<16;i+=4) {
            V4 v=mul({b.a[i],b.a[i+1],b.a[i+2],b.a[i+3]});
            m.a[i]=v.x;m.a[i+1]=v.y;m.a[i+2]=v.z;m.a[i+3]=v.w;
        }
        return m;
    }
};
static_assert(sizeof(Matrix)==64);
struct Viewport { float left,top,width,height; };
struct Face { Vec3 a,b,c; };
struct Mesh {
    Matrix model;
    std::vector<Vec3> vertices;
    std::vector<uint32_t> indices;
};
inline float Plane(V4 v,int p) {
    switch(p) {
        case 0:return v.w-1e-6f;
        case 1:return v.w+v.z;
        case 2:return v.w-v.z;
        case 3:return v.w+v.x;
        case 4:return v.w-v.x;
        case 5:return v.w+v.y;
        default:return v.w-v.y;
    }
}
inline bool Finite(V4 a) {return std::isfinite(a.x)&&std::isfinite(a.y)&&std::isfinite(a.z)&&std::isfinite(a.w);}
template<class F> void Clip(V4 a,V4 b,V4 c,const Viewport& vp,F& emit) {
    if(!Finite(a)||!Finite(b)||!Finite(c)) return;
    // Fast path for triangles already inside all clip planes.
    auto inside=[](V4 p){return p.w>1e-6f && std::abs(p.x)<=p.w &&
        std::abs(p.y)<=p.w && std::abs(p.z)<=p.w;};
    if(inside(a)&&inside(b)&&inside(c)){
        auto screen=[&](V4 p){return Vec3{vp.left+(1+p.x/p.w)*vp.width*.5f,
                vp.top+(1-p.y/p.w)*vp.height*.5f,p.z/p.w};};
        emit(Face{screen(a),screen(b),screen(c)});
        return;
    }
    V4 first[12]={a,b,c},second[12];
    V4 *src=first,*dst=second;
    int n=3;
    for(int plane=0;plane<7;++plane){
        int k=0;
        V4 prev=src[n-1];float dp=Plane(prev,plane);
        for(int j=0;j<n;++j){
            V4 cur=src[j];float d=Plane(cur,plane);
            if((d>=0)!=(dp>=0)){
                float t=dp/(dp-d);
                dst[k++]={prev.x+(cur.x-prev.x)*t,prev.y+(cur.y-prev.y)*t,
                          prev.z+(cur.z-prev.z)*t,prev.w+(cur.w-prev.w)*t};
            }
            if(d>=0) dst[k++]=cur;
            prev=cur;dp=d;
        }
        if(k<3)return;
        n=k;std::swap(src,dst);
    }
    Vec3 out[12];
    for(int j=0;j<n;++j){
        auto v=src[j];
        if(!Finite(v)||v.w<=0)return;
        out[j]={vp.left+(1+v.x/v.w)*vp.width*.5f,vp.top+(1-v.y/v.w)*vp.height*.5f,v.z/v.w};
    }
    for(int i=2;i<n;++i)emit(Face{out[0],out[i-1],out[i]});
}
template<class F> void Project(const Mesh& mesh,const Matrix& vp,const Viewport& rect,F emit) {
    auto m=vp*mesh.model;
    std::vector<V4> v;v.reserve(mesh.vertices.size());
    for(auto p:mesh.vertices)v.push_back(m.mul({p.x,p.y,p.z,1}));
    auto& idx=mesh.indices;
    for(size_t i=0;i+2<idx.size();i+=3){
        auto a=idx[i],b=idx[i+1],c=idx[i+2];
        if(a<v.size() && b<v.size() && c<v.size()) Clip(v[a],v[b],v[c],rect,emit);
    }
}
inline float Edge(Vec3 a,Vec3 b,float x,float y){return (b.x-a.x)*(y-a.y)-(b.y-a.y)*(x-a.x);}
inline bool Contains(const Face& f,float x,float y,float& z){
    auto [a,b,c]=f;
    float area=Edge(a,b,c.x,c.y);
    if(std::abs(area)<1e-7f)return false;
    float u=Edge(b,c,x,y)/area,v=Edge(c,a,x,y)/area,t=1-u-v;
    if(u< -1e-6f||v< -1e-6f||t< -1e-6f)return false;
    z=u*a.z+v*b.z+t*c.z;
    return std::isfinite(z);
}
// A triangle with all three vertices outside one side of the pixel cannot
// cover its centre. Test in homogeneous space, including near-plane crossings.
inline float PixelDepth(const Mesh& mesh,const Matrix& vp,const Viewport& rect,float x,float y){
    auto m=vp*mesh.model;
    float u=(x-rect.left)*2/rect.width-1,v=1-(y-rect.top)*2/rect.height;
    struct P{V4 q;unsigned sides;};
    std::vector<P> points;points.reserve(mesh.vertices.size());
    for(auto p:mesh.vertices){
        V4 q=m.mul({p.x,p.y,p.z,1});
        float dx=q.x-u*q.w,dy=q.y-v*q.w;
        float eps=1e-5f*(1+std::abs(q.w));
        points.push_back({q,unsigned((dx< -eps)|((dx>eps)<<1)|((dy< -eps)<<2)|((dy>eps)<<3))});
    }
    float best=2;
    auto hit=[&](const Face& face){
        float z;
        if(Contains(face,x,y,z))best=std::min(best,z);
    };
    auto& idx=mesh.indices;
    for(size_t i=0;i+2<idx.size();i+=3){
        auto a=idx[i],b=idx[i+1],c=idx[i+2];
        if(a>=points.size()||b>=points.size()||c>=points.size())continue;
        if(points[a].sides&points[b].sides&points[c].sides)continue;
        Clip(points[a].q,points[b].q,points[c].q,rect,hit);
    }
    return best;
}
// Keep separate labels even for adjacent selected objects. Shared triangle edges
// disappear because the final edge pass only compares Renderer IDs.
struct Buffer {
    int w{},h{};
    float sx{},sy{};
    std::vector<int> ids;
    std::vector<float> depth;
    bool resize(int width,int height) {
        if(width<=0||height<=0||width>16384||height>16384)return false;
        double scale=std::min(1.0,std::sqrt(2400000.0/(double(width)*height)));
        w=std::max(1,int(width*scale));h=std::max(1,int(height*scale));
        sx=float(w)/width;sy=float(h)/height;
        ids.assign(size_t(w)*h,0);depth.assign(ids.size(),2.f);
        return true;
    }
    void draw(Face f,int id) {
        for(auto p:{&f.a,&f.b,&f.c}){p->x*=sx;p->y*=sy;}
        auto [a,b,c]=f;
        int l=std::max(0,int(std::floor(std::min({a.x,b.x,c.x}))));
        int r=std::min(w-1,int(std::ceil(std::max({a.x,b.x,c.x}))));
        int t=std::max(0,int(std::floor(std::min({a.y,b.y,c.y}))));
        int end=std::min(h-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
        for(int y=t;y<=end;++y)for(int x=l;x<=r;++x){
            int i=y*w+x;
            float z;
            if(Contains(f,x+.5f,y+.5f,z) && z<depth[i]){ids[i]=id;depth[i]=z;}
        }
    }
    static uint32_t premul(int rgb,unsigned a){
        auto ch=[&](int shift){return (((rgb>>shift)&255)*a+127)/255;};
        return (a<<24)|(ch(16)<<16)|(ch(8)<<8)|ch(0);
    }
    bool paint(uint32_t* pixels,int hover,const std::set<int>& selected,int pickedColor=0x39F3DA,int hoverColor=0xFFD265){
        std::fill_n(pixels,ids.size(),0u);
        bool visible=false;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            int k=y*w+x,id=ids[k];
            if(!id)continue;
            if((!x||ids[k-1]==id)&&(x+1==w||ids[k+1]==id)&&
               (!y||ids[k-w]==id)&&(y+1==h||ids[k+w]==id))continue;
            bool pick=selected.contains(id);
            if(!pick&&id!=hover)continue;
            visible=true;
            int color=pick?pickedColor:hoverColor;
            for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx){
                int px=x+dx,py=y+dy,d=dx*dx+dy*dy;
                if(px<0||py<0||px>=w||py>=h||d>10)continue;
                unsigned alpha=d==0?255:d==1?214:d==2?138:d<=4?76:d<=5?42:14;
                auto& dest=pixels[py*w+px];
                if((dest>>24)<alpha)dest=premul(color,alpha);
            }
        }
        return visible;
    }
};
}
