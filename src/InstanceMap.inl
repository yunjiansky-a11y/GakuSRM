// Native data only. Zero is background. Labels index objects, not Unity IDs.
namespace Seg {
struct Object {
    int id;
    std::string name,label,parent,type;
    bool selected;
    Silhouette::Mesh mesh;
    std::string skipped;
};
struct Frame {
    int w,h;
    Silhouette::Matrix vp;
    Silhouette::Viewport rect;
    std::vector<Object> objects;
};
bool SizeOK(int w,int h){return w>0&&h>0&&w<=8192&&h<=8192&&int64_t(w)*h<=8847360;}
std::vector<int> Cpu(const Frame& f){
    Silhouette::Buffer b;
    b.w=f.w;b.h=f.h;b.sx=b.sy=1;
    b.ids.assign(size_t(f.w)*f.h,0);
    b.depth.assign(b.ids.size(),2.f);
    int label=0;
    for(auto& o:f.objects){
        ++label;
        if(o.skipped.empty())Silhouette::Project(o.mesh,f.vp,f.rect,[&](auto face){b.draw(face,label);});
    }
    return std::move(b.ids);
}
struct Vertex {Silhouette::V4 pos;uint32_t label;};
static_assert(sizeof(Vertex)==20);
Vertex ToGpu(Silhouette::V4 v,uint32_t label){
    v.z=(v.z+v.w)*.5f;
    return {v,label};
}
uint32_t Colour(unsigned i){return (i*0x9e3779u)&0xffffffu;}
std::string Quote(const std::string& s){
    std::string out="\"";
    for(unsigned char c:s){
        if(c<32){char tmp[8];snprintf(tmp,sizeof tmp,"\\u%04x",unsigned(c));out+=tmp;}
        else {if(c=='"'||c=='\\')out+='\\';out+=char(c);}
    }
    return out+'"';
}
struct Stats{size_t drawn=0,missing=0;};
template<class Write>
Stats Export(const Frame& f,std::vector<int>& ids,const std::string& backend,Write write){
    static_assert(sizeof(int)==4);
    if(ids.size()!=size_t(f.w)*f.h)throw std::runtime_error("invalid dimensions");
    Stats stats;
    std::vector<size_t> counts(f.objects.size()+1);
    for(int i:ids)++counts.at(i);
    std::string json="{\"width\":"+std::to_string(f.w)+",\"height\":"+std::to_string(f.h)+
        ",\"backend\":"+Quote(backend)+",\"format\":\"signed-int32-le, row-major, top-left, 0=unassigned\",\"unassigned\":"+
        std::to_string(counts[0])+",\"objects\":[";
    for(size_t i=1;i<counts.size();i++){
        auto& o=f.objects[i-1];if(i>1)json+=',';
        char colour[10];snprintf(colour,sizeof colour,"#%06X",Colour(i));
        json+="{\"id\":"+std::to_string(o.id)+",\"name\":"+Quote(o.name)+",\"label\":"+Quote(o.label)+
              ",\"parent\":"+Quote(o.parent)+",\"type\":"+Quote(o.type)+",\"colour\":"+Quote(colour)+
              ",\"selected\":"+(o.selected?"true":"false")+",\"pixels\":"+std::to_string(counts[i])+
              ",\"skipped\":"+Quote(o.skipped)+"}";
        stats.drawn+=counts[i]!=0;stats.missing+=!o.skipped.empty();
    }
    json+="]}";
    // Top-down, 32 bit BI_RGB. Use byte stores for unaligned BMP fields.
    std::vector<uint8_t> bmp(54+ids.size()*4);
    auto put=[&](int off,uint32_t n){memcpy(bmp.data()+off,&n,4);};
    bmp[0]='B';bmp[1]='M';put(2,bmp.size());put(10,54);put(14,40);
    put(18,f.w);put(22,-f.h);put(26,1|(32u<<16));put(34,ids.size()*4);
    for(size_t i=0;i<ids.size();++i)put(54+i*4,0xff000000|Colour(ids[i]));
    write("instances.bmp",bmp.data(),bmp.size());
    for(size_t i=0;i<ids.size();++i){
        int k=ids[i];
        put(54+i*4,k&&f.objects[k-1].selected?0xffffffff:0xff000000);
        if(k)ids[i]=f.objects[k-1].id;
    }
    write("selected.bmp",bmp.data(),bmp.size());
    write("ids.i32",ids.data(),ids.size()*4);
    write("objects.json",json.data(),json.size());
    return stats;
}
}
