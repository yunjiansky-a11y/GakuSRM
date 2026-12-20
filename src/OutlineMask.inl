// Single-renderer silhouettes only need coverage. Each word represents 64 pixels.
// Triangles write horizontal spans. Boundary detection uses four bit neighbours.
namespace Silhouette {
struct OutlineMask {
    int w{},h{},pitch{};
    std::vector<uint64_t> bits;
    void reset(int width,int height) {
        w=width;h=height;pitch=(w+63)/64;
        bits.assign(size_t(pitch)*height,0);
    }
    void span(int y,int l,int r){
        if(r<l||l>=w||r<0)return;
        l=std::max(0,l);r=std::min(w-1,r);
        auto row=bits.data()+size_t(y)*pitch;
        int a=l>>6,b=r>>6;
        uint64_t low=~uint64_t(0)<<(l&63),high=~uint64_t(0)>>(63-(r&63));
        if(a==b)row[a]|=low&high;
        else{row[a]|=low;std::fill(row+a+1,row+b,~uint64_t(0));row[b]|=high;}
    }
    void triangle(Face f){
        auto [a,b,c]=f;
        if(a.y>b.y)std::swap(a,b);
        if(b.y>c.y)std::swap(b,c);
        if(a.y>b.y)std::swap(a,b);
        if(c.y-a.y<1e-6f||std::abs(Edge(a,b,c.x,c.y))<1e-7f)return;
        float slope=(c.x-a.x)/(c.y-a.y);
        auto half=[&](Vec3 u,Vec3 v){
            int top=std::max(0,int(std::ceil(u.y-.5f)));
            int end=std::min(h,int(std::ceil(v.y-.5f)));
            if(top>=end||v.y<=u.y)return;
            float other=(v.x-u.x)/(v.y-u.y);
            for(int y=top;y<end;++y){
                float x0=a.x+(y+.5f-a.y)*slope;
                float x1=u.x+(y+.5f-u.y)*other;
                if(x0>x1)std::swap(x0,x1);
                span(y,int(std::ceil(x0-.5001f)),int(std::floor(x1-.4999f)));
            }
        };
        half(a,b);half(b,c);
    }
    bool paint(uint32_t* dst,int color){
        std::fill_n(dst,size_t(w)*h,0u);
        uint32_t brush[11]{};
        for(int d=0;d<=10;++d)brush[d]=Buffer::premul(color,d==0?255:d==1?214:d==2?138:d<=4?76:d<=5?42:14);
        bool visible=false;
        for(int y=0;y<h;++y)for(int j=0;j<pitch;++j){
            auto i=y*pitch+j;
            uint64_t m=bits[i];
            if(!m)continue;
            auto left=(m<<1)|(j?bits[i-1]>>63:1);
            auto right=(m>>1)|(j+1<pitch?bits[i+1]<<63:uint64_t(1)<<((w-1)&63));
            auto edge=m&~(left&right&(y?bits[i-pitch]:m)&(y+1<h?bits[i+pitch]:m));
            while(edge){
                int x=j*64+__builtin_ctzll(edge);
                edge&=edge-1;visible=true;
                for(int dy=-3;dy<=3;++dy){
                    if(y+dy<0||y+dy>=h)continue;
                    auto p=dst+(y+dy)*w;
                    for(int dx=-3;dx<=3;++dx){
                        int d=dx*dx+dy*dy;
                        if(x+dx>=0&&x+dx<w&&d<=10)p[x+dx]=std::max(p[x+dx],brush[d]);
                    }
                }
            }
        }
        return visible;
    }
};
}
