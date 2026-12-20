#include <bits/stdc++.h>
struct Vec3{float x,y,z;};
#include "../src/Silhouette.inl"
#include "../src/Contour3D.inl"
using namespace Contour3D;
int main(){
    Matrix eye{};for(int i=0;i<16;i+=5)eye.a[i]=1;
    Viewport r{0,0,1920,1080};
    Topology topo;Strip s;
    Mesh m{eye,{{-1,-1,0},{1,-1,0},{1,1,0},{-1,1,0},{-1,-1,0},{1,1,0}},{0,1,2,4,5,3}};
    assert(s.Build(topo,m,eye,r)&&s.vertices.size()==16&&s.indices.size()==48);
    assert(topo.edges.size()==5);
    auto initial=s.vertices;
    m.model.a[12]=.4f;
    assert(s.Build(topo,m,eye,r)&&memcmp(s.vertices.data(),initial.data(),initial.size()*sizeof(Vec3))==0);
    // The child inherits translation independently, even without a geometry upload.
    assert(std::abs(m.model.mul({initial[0].x,initial[0].y,0,1}).x-initial[0].x-.4f)<1e-5f);
    Matrix p{};p.a[0]=1;p.a[5]=1.7f;p.a[10]=-1.002f;p.a[11]=-1;p.a[14]=-.2002f;
    for(int frame=0;frame<120;frame++){
        float t=frame*.01f;
        m.model.a[0]=m.model.a[10]=cos(t);
        m.model.a[2]=-sin(t);m.model.a[8]=sin(t);m.model.a[14]=-3-3*t;
        m.vertices[1].y=-1+t*.2f;
        assert(s.Build(topo,m,p,r)&&s.vertices.size()==16);
        auto screen=[&](Vec3 local){
            auto q=(p*m.model).mul({local.x,local.y,local.z,1});
            return Vec3{q.x/q.w*960,q.y/q.w*540,q.z/q.w};
        };
        auto l=screen(s.vertices[0]),b=screen(s.vertices[1]),a=screen(m.vertices[0]);
        assert(std::abs(std::hypot(l.x-b.x,l.y-b.y)-3.3f)<.01f);
        assert(std::abs(l.z-a.z)<.00001f);
        assert(std::hypot(.5f*(l.x+b.x)-a.x,.5f*(l.y+b.y)-a.y)<1);
    }
    // A fold changes a shared edge into a silhouette.
    m.model=eye;m.vertices[3]={.5,-.8f,0};
    assert(s.Build(topo,m,eye,r)&&s.vertices.size()==20);
    assert(!s.Build(topo,m,Matrix{},r));
    m.indices[0]=9999;assert(!s.Build(topo,m,eye,r));
    puts("PASS UV seam weld, no internal diagonal, rigid parent motion, 120 perspective poses, depth, fold, invalid mesh");
}
