#include "InstanceMap.inl"
#include "InstanceGPU.inl"
namespace Seg {
std::future<std::string> job;
bool preparing=false;
int cameraId{},afterId{};
size_t remaining{};
ULONGLONG deadline{};
std::filesystem::path root;
std::string Save(Frame f,std::filesystem::path base){
    namespace fs=std::filesystem;
    std::vector<int> ids;
    std::string backend="D3D11",stage;
    if(!Gpu(f,ids,stage)||std::none_of(ids.begin(),ids.end(),[](int x){return x!=0;})){
        backend="CPU ("+stage+")";
        ids=Cpu(f);
    }
    SYSTEMTIME t{};GetLocalTime(&t);
    char date[64];
    snprintf(date,sizeof date,"%04d%02d%02d-%02d%02d%02d-%03d",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds);
    fs::create_directories(base);
    auto tmp=base/(std::string(date)+".partial");
    if(!fs::create_directory(tmp))throw std::runtime_error("duplicate output");
    // Only the directory created by this invocation may be removed on failure.
    struct Partial {
        const fs::path& path;
        bool committed=false;
        ~Partial(){if(!committed){std::error_code ec;fs::remove_all(path,ec);}}
    } partial{tmp};
    auto stats=Export(f,ids,backend,[&](const char* name,const void* data,size_t n){
        std::ofstream file(tmp/name,std::ios::binary);
        file.exceptions(std::ios::failbit|std::ios::badbit);
        file.write(static_cast<const char*>(data),n);file.close();
    });
    fs::rename(tmp,base/date);partial.committed=true;
    return backend+" 有像素 "+std::to_string(stats.drawn)+" 项，跳过 "+std::to_string(stats.missing)+
        " 项。plugins/GakuSRM-Masks/"+date;
}
void Cancel(const char* reason){
    preparing=false;Report(reason);Publish();
}
void Poll(HWND win){
    if(job.valid()&&job.wait_for(std::chrono::seconds(0))==std::future_status::ready){
        try{Report(job.get());}catch(...){Report("分割导出失败，请检查插件目录写入权限和磁盘空间");}
        Publish();
    }
    if(!preparing)return;
    if(GetTickCount64()>deadline){Cancel("分割超时，请回到游戏后重试");return;}
    if(!win)return;
    View v;
    if(!v.Open(win)||!v.canProject||!SizeOK(v.client.right,v.client.bottom)){
        Cancel("相机不可用或窗口超过 8847360 像素");return;
    }
    int cid=GetId(v.camera);
    if(!cameraId){
        if(!cid||!Scan(v.mask)){Cancel("无法获取分割场景");return;}
        cameraId=cid;
    }
    if(cameraId!=cid){Cancel("相机发生变化，已取消分割");return;}
    // Warm up only static buffers. No transforms or poses are reused in the output.
    if(findById&&remaining){
        v.explicitPick=true;v.attempts=2;v.transferLeft=remaining;
        auto it=entities.upper_bound(afterId);
        int steps=0;
        for(;it!=entities.end()&&v.attempts>0&&steps<12&&v.transferLeft;++it){
            auto& [id,e]=*it;afterId=id;
            if(!e.visible||e.type!="MeshRenderer")continue;
            ++steps;Shape(v,id,e,false);v.geometry.clear();
        }
        remaining=v.transferLeft;
        if(it!=entities.end()&&remaining)return;
    }
    preparing=false;
    // Single tick for all final geometry, visibility and camera matrices.
    if(!Scan(v.mask)){Cancel("无法刷新分割场景");return;}
    v.geometry.clear();v.explicitPick=true;v.attempts=findById?2:8;
    v.transferLeft=remaining;v.trianglesLeft=2400000;
    Frame f{int(v.client.right),int(v.client.bottom),v.vp,v.rect,{}};
    size_t bytes=96*1024*1024;
    int good=0;
    for(auto& [id,e]:entities){
        if(!e.visible)continue;
        Object o{id,e.name,e.label,e.parent,e.type,selected.contains(id),{},{}};
        if(!v.trianglesLeft||!bytes)o.skipped="capture limit";
        else {
            auto& g=Shape(v,id,e,false);
            size_t n=g.native.vertices.size()*sizeof(Vec3)+g.native.indices.size()*4;
            if(!g.valid)o.skipped=g.reason;
            else if(n>bytes){o.skipped="memory limit";bytes=0;}
            else {bytes-=n;o.mesh=std::move(g.native);++good;}
            v.geometry.clear();
        }
        f.objects.push_back(std::move(o));
    }
    if(!good){Cancel("未读取到可分割的网格");return;}
    job=std::async(std::launch::async,Save,std::move(f),root);
    Report("正在生成实例图和选中遮罩…");Publish();
}
void Request(){
    if(job.valid()||preparing){Report("上一份分割仍在处理");return;}
    if(g_webAssetsDir.empty()){Report("插件目录未知");return;}
    root=std::filesystem::path(g_webAssetsDir).parent_path()/L"GakuSRM-Masks";
    preparing=true;cameraId=0;afterId=INT_MIN;remaining=64*1024*1024;
    deadline=GetTickCount64()+30000;
    Report("请回到游戏窗口，等待网格预读和分割完成");
}
}
