// Only use public managed Mesh and GraphicsBuffer methods. Never retain the
// graphics wrappers, touch a native device pointer or alter buffer targets.
namespace Readback {
    struct Range {uint32_t start,count,base;};
    struct Layout {
        int vertices{},stride{},offset{},format{},indexBytes{};
        std::vector<Range> ranges;
    };
    float Half(uint16_t h){
        int e=(h>>10)&31,m=h&1023;
        if(e==31)return NAN;
        float x=e?std::ldexp(float(1024+m),e-25):std::ldexp(float(m),-24);
        return h&32768?-x:x;
    }
    bool Decode(const Layout& l,const std::vector<uint8_t>& vb,const std::vector<uint8_t>& ib,Silhouette::Mesh& out){
        if(l.vertices<1||l.vertices>500000||l.stride<=0||l.stride>2048||l.offset<0||
           (l.format!=0&&l.format!=1)||l.offset>l.stride-(l.format?6:12)||
           (l.indexBytes!=2&&l.indexBytes!=4)||vb.size()<size_t(l.vertices)*l.stride||ib.size()%l.indexBytes)return false;
        std::vector<Vec3> points;
        std::vector<uint32_t> indices;
        points.reserve(l.vertices);
        for(int i=0;i<l.vertices;++i){
            const auto* src=vb.data()+size_t(i)*l.stride+l.offset;
            Vec3 p{};
            if(!l.format)memcpy(&p,src,12);
            else {uint16_t raw[3];memcpy(raw,src,6);p={Half(raw[0]),Half(raw[1]),Half(raw[2])};}
            if(!(std::abs(p.x)<1e8f&&std::abs(p.y)<1e8f&&std::abs(p.z)<1e8f))return false;
            points.push_back(p);
        }
        bool nondegenerate=false;
        for(auto r:l.ranges){
            if(r.count%3||size_t(r.start)+r.count>ib.size()/l.indexBytes||indices.size()+r.count>1500000)return false;
            for(uint32_t j=0;j<r.count;++j){
                uint32_t k=0;
                memcpy(&k,ib.data()+(size_t(r.start)+j)*l.indexBytes,l.indexBytes);
                if(uint64_t(k)+r.base>=points.size())return false;
                indices.push_back(k+r.base);
                auto n=indices.size();
                if(n%3==0&&indices[n-1]!=indices[n-2]&&indices[n-1]!=indices[n-3]&&indices[n-2]!=indices[n-3])nondegenerate=true;
            }
        }
        if(!nondegenerate)return false;
        out.vertices.swap(points);out.indices.swap(indices);
        return true;
    }
    struct Methods {
        void *vb{},*ib{},*count{},*stride{},*data{},*dispose{},*nv{},*stream{},*offset{},*fmt{},*dim{},
             *indexFmt{},*sub{},*start{},*num{},*base{},*topology{};
        bool ready=false;
    } api;
    void Bind(void* mesh,void* buffer,HMODULE module){
        auto bind=[](void* cls,const char* name,int n=0){return cls?g_api.methodFromName(cls,name,n):nullptr;};
        auto& a=api;
        a.vb=bind(mesh,"GetVertexBuffer",1);a.ib=bind(mesh,"GetIndexBuffer");
        a.count=bind(buffer,"get_count");a.stride=bind(buffer,"get_stride");
        a.data=Exact(module,buffer,"GetData",{"Array"});
        a.dispose=bind(buffer,"Dispose");
        if(!a.dispose)a.dispose=bind(buffer,"Release");
        a.nv=bind(mesh,"get_vertexCount");a.stream=bind(mesh,"GetVertexAttributeStream",1);
        a.offset=bind(mesh,"GetVertexAttributeOffset",1);a.fmt=bind(mesh,"GetVertexAttributeFormat",1);
        a.dim=bind(mesh,"GetVertexAttributeDimension",1);
        a.indexFmt=bind(mesh,"get_indexFormat");a.sub=bind(mesh,"get_subMeshCount");
        a.start=bind(mesh,"GetIndexStart",1);a.num=bind(mesh,"GetIndexCount",1);
        a.base=bind(mesh,"GetBaseVertex",1);a.topology=bind(mesh,"GetTopology",1);
        a.ready=a.vb&&a.ib&&a.count&&a.stride&&a.data&&a.dispose&&a.nv&&a.stream&&a.offset&&a.fmt&&a.dim&&
                a.indexFmt&&a.sub&&a.start&&a.num&&a.base&&a.topology&&g_api.arrayNew&&g_byteClass;
        Log("[Pick] GPU readback ready=%d vb=%p ib=%p getData=%p dispose=%p stream=%p offset=%p fmt=%p dim=%p start=%p num=%p base=%p topology=%p",
            int(a.ready),a.vb,a.ib,a.data,a.dispose,a.stream,a.offset,a.fmt,a.dim,a.start,a.num,a.base,a.topology);
    }
    struct Entry {
        uintptr_t identity{};
        ULONGLONG time{};
        Silhouette::Mesh mesh;
        const char* error=nullptr;
        size_t bytes()const{return mesh.vertices.size()*sizeof(Vec3)+mesh.indices.size()*4;}
    };
    std::map<int,Entry> cache;
    size_t used{};
    void Clear(){cache.clear();used=0;}
    bool Copy(void* buffer,std::vector<uint8_t>& dst,int& stride,size_t& budget){
        if(!buffer)return false;
        struct Release {void* b;~Release(){Invoke(b,api.dispose,nullptr);}} release{buffer};
        int n{};
        if(!Value(buffer,api.count,n)||!Value(buffer,api.stride,stride)||n<=0||stride<=0||stride>2048)return false;
        size_t bytes=size_t(n)*stride;
        if(bytes>budget||bytes>12*1024*1024)return false;
        budget-=bytes;
        auto arr=g_api.arrayNew(g_byteClass,bytes);
        if(!arr||g_api.arrayLength(arr)!=bytes)return false;
        void* args[]={arr};
        bool success=false;
        Invoke(buffer,api.data,args,&success);
        if(!success)return false;
        auto p=static_cast<const uint8_t*>(arr)+0x20;
        dst.assign(p,p+bytes);
        return true;
    }
    const char* Fetch(void* obj,Silhouette::Mesh& mesh,size_t& budget){
        Layout l;
        int attr=0,stream{},dim{},indexFmt{},sub{};
        void* a[]={&attr};
        if(!Value(obj,api.nv,l.vertices)||l.vertices<=0||l.vertices>500000||
           !Value(obj,api.stream,stream,a)||stream<0||stream>3||
           !Value(obj,api.offset,l.offset,a)||!Value(obj,api.fmt,l.format,a)||
           !Value(obj,api.dim,dim,a)||dim<3||dim>4||l.format<0||l.format>1)return "position layout";
        if(!Value(obj,api.indexFmt,indexFmt)||indexFmt<0||indexFmt>1||
           !Value(obj,api.sub,sub)||sub<1||sub>256)return "index layout";
        l.indexBytes=indexFmt?4:2;
        for(int i=0;i<sub;++i){
            void* arg[]={&i};Range r{};int topology{};
            if(!Value(obj,api.topology,topology,arg)||topology!=0||
               !Value(obj,api.start,r.start,arg)||!Value(obj,api.num,r.count,arg)||
               !Value(obj,api.base,r.base,arg))return "submesh layout";
            l.ranges.push_back(r);
        }
        std::vector<uint8_t> vb,ib;
        void* vArgs[]={&stream};
        if(!Copy(Invoke(obj,api.vb,vArgs),vb,l.stride,budget))return "vertex read";
        int stride{};
        if(!Copy(Invoke(obj,api.ib,nullptr),ib,stride,budget)||stride!=l.indexBytes)return "index read";
        if(!Decode(l,vb,ib,mesh))return "buffer validation";
        return nullptr;
    }
    bool Load(void* obj,Silhouette::Mesh& dst,bool click,size_t& budget,int& attempts,const char*& reason){
        if(!obj||!api.ready)return false;
        int id=GetId(obj);
        if(!id)return false;
        auto key=reinterpret_cast<uintptr_t>(obj);
        auto now=GetTickCount64();
        auto it=cache.find(id);
        if(it!=cache.end()&&(it->second.identity!=key||(it->second.error&&now-it->second.time>5000))){
            used-=it->second.bytes();cache.erase(it);it=cache.end();
        }
        if(it==cache.end()){
            if(!click||attempts<=0||!budget)return false;
            --attempts;
            if(used>=48*1024*1024||cache.size()>=256)Clear();
            auto& entry=cache[id];
            entry.identity=key;entry.time=now;
            entry.error=Fetch(obj,entry.mesh,budget);
            used+=entry.bytes();
            Log("[Pick] GPU mesh=%d result=%s vertices=%zu indices=%zu ms=%llu",id,
                entry.error?entry.error:"ok",entry.mesh.vertices.size(),entry.mesh.indices.size(),GetTickCount64()-now);
            it=cache.find(id);
        }
        if(it->second.error){reason=it->second.error;return false;}
        dst.vertices=it->second.mesh.vertices;dst.indices=it->second.mesh.indices;
        return true;
    }
}
