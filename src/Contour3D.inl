// Camera-facing ribbons in the renderer's LOCAL coordinates. No screen surface.
namespace Contour3D {
using namespace Silhouette;
struct EdgePair {uint32_t a,b;};
struct Topology {
    std::vector<uint32_t> indices,edgeId;
    std::vector<EdgePair> edges;
    std::vector<uint8_t> sides;
    std::vector<V4> clip;
    size_t nv=0;
    bool Build(const Mesh& mesh){
        if(nv==mesh.vertices.size()&&mesh.indices==indices)return !edges.empty();
        *this={};
        if(mesh.indices.empty()||mesh.indices.size()%3||mesh.indices.size()>1200000||mesh.vertices.size()>500000)return false;
        for(auto i:mesh.indices)if(i>=mesh.vertices.size())return false;
        // Weld coincident positions at UV seams but keep original vertex references.
        struct Pos {float x,y,z;bool operator==(const Pos&)const=default;};
        struct Hash {size_t operator()(Pos p)const{
            auto h=std::hash<float>{};return h(p.x)^(h(p.y)*16777619u)^(h(p.z)*2654435761u);
        }};
        std::unordered_map<Pos,uint32_t,Hash> weld;
        std::vector<uint32_t> canonical;
        for(auto p:mesh.vertices){
            if(!std::isfinite(p.x+p.y+p.z))return false;
            canonical.push_back(weld.try_emplace(Pos{p.x,p.y,p.z},uint32_t(canonical.size())).first->second);
        }
        std::unordered_map<uint64_t,uint32_t> lookup;
        lookup.reserve(mesh.indices.size()/2);
        nv=mesh.vertices.size();indices=mesh.indices;clip.resize(nv);
        edgeId.reserve(indices.size());
        for(size_t j=0;j<indices.size();j+=3)for(int k=0;k<3;k++){
            auto a=canonical[indices[j+k]],b=canonical[indices[j+(k+1)%3]];
            if(a>b)std::swap(a,b);
            auto [it,fresh]=lookup.try_emplace((uint64_t(a)<<32)|b,uint32_t(edges.size()));
            if(fresh)edges.push_back({a,b});
            edgeId.push_back(it->second);
        }
        sides.resize(edges.size());return true;
    }
};
bool Inverse(const Matrix& m,Matrix& inv){
    double a[4][8]{};
    for(int i=0;i<4;i++){for(int j=0;j<4;j++)a[i][j]=m.a[4*j+i];a[i][4+i]=1;}
    for(int i=0;i<4;i++){
        int best=i;
        for(int j=i+1;j<4;j++)if(std::abs(a[j][i])>std::abs(a[best][i]))best=j;
        if(!(std::abs(a[best][i])>1e-11))return false;
        if(best!=i)std::swap(a[i],a[best]);
        double v=a[i][i];for(auto& x:a[i])x/=v;
        for(int j=0;j<4;j++)if(j!=i){
            double scale=a[j][i];
            for(int k=0;k<8;k++)a[j][k]-=scale*a[i][k];
        }
    }
    for(int i=0;i<4;i++)for(int j=0;j<4;j++)inv.a[4*j+i]=float(a[i][4+j]);
    return true;
}
struct Strip {
    std::vector<Vec3> vertices;
    std::vector<int> indices;
    bool Build(Topology& t,const Mesh& mesh,const Matrix& vp,const Viewport& rect,float radius=1.65f){
        vertices.clear();indices.clear();
        if(!(rect.width>0&&rect.height>0)||!t.Build(mesh))return false;
        Matrix m=vp*mesh.model,inv{};
        if(!Inverse(m,inv))return false;
        for(size_t i=0;i<t.nv;i++){
            auto p=mesh.vertices[i];
            t.clip[i]=m.mul({p.x,p.y,p.z,1});
            if(!Finite(t.clip[i]))return false;
        }
        std::fill(t.sides.begin(),t.sides.end(),0);
        // Flags: winding in projected homogeneous space, and multiple incident faces.
        for(size_t j=0;j<t.indices.size();j+=3){
            auto a=t.clip[t.indices[j]],b=t.clip[t.indices[j+1]],c=t.clip[t.indices[j+2]];
            float det=(b.x-a.x)*((c.y-a.y)*a.w-(c.w-a.w)*a.y)
                     -(b.y-a.y)*((c.x-a.x)*a.w-(c.w-a.w)*a.x)
                     +(b.w-a.w)*((c.x-a.x)*a.y-(c.y-a.y)*a.x);
            if(det==0)continue;
            for(int k=0;k<3;k++){
                auto& flags=t.sides[t.edgeId[j+k]];
                flags|=(flags?4:0)|(det>0?1:2);
            }
        }
        for(size_t j=0;j<t.edges.size();j++){
            auto flags=t.sides[j];
            if(!flags||((flags&4)&&(flags&3)!=3))continue;
            auto [i,k]=t.edges[j];
            auto a=t.clip[i],b=t.clip[k];
            if(a.w<1e-5f||b.w<1e-5f)continue;
            if((a.z< -a.w&&b.z< -b.w)||(a.z>a.w&&b.z>b.w))continue;
            float dx=(b.x/b.w-a.x/a.w)*rect.width,dy=(b.y/b.w-a.y/a.w)*rect.height;
            float length=std::sqrt(dx*dx+dy*dy);
            if(!(length>.001f)||!std::isfinite(length))continue;
            dx/=length;dy/=length;
            // Offset a real endpoint in its tangent plane at the same clip depth.
            // Inverting only the displacement avoids losing precision far from the origin.
            auto offset=[&](Vec3 p,V4 q,float side,float cap){
                float x=2*radius*(-dy*side+dx*cap)/rect.width;
                float y=2*radius*( dx*side+dy*cap)/rect.height;
                auto d=inv.mul({x*q.w,y*q.w,0,0});
                return Vec3{(p.x+d.x)/(1+d.w),(p.y+d.y)/(1+d.w),(p.z+d.z)/(1+d.w)};
            };
            if(vertices.size()>=64000)return false;
            int v=int(vertices.size());
            Vec3 quad[]={offset(mesh.vertices[i],a,1,-.45f),offset(mesh.vertices[i],a,-1,-.45f),
                         offset(mesh.vertices[k],b,-1,.45f),offset(mesh.vertices[k],b,1,.45f)};
            for(auto p:quad)if(!std::isfinite(p.x+p.y+p.z))return false;
            vertices.insert(vertices.end(),quad,quad+4);
            indices.insert(indices.end(),{v,v+1,v+2,v,v+2,v+3,v+2,v+1,v,v+3,v+2,v});
        }
        return true;
    }
};
}
