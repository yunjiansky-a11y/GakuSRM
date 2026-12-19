// The worker owns native copies only. Unity objects are resolved on Tick.
namespace PixelPick {
struct Result {int id=0;std::string stage;};
std::future<Result> job;
std::unique_ptr<Seg::Pipeline> pipeline;
struct Pending {
    int camera;
    bool add;
    uint64_t deadline;
    std::vector<std::pair<int,uint64_t>> identities;
};
std::optional<Pending> request;
Result Render(Seg::Frame frame){
    Result result;
    try {
        if(!pipeline){
            auto next=std::make_unique<Seg::Pipeline>();
            if(!next->Init(1,1,result.stage))return result;
            pipeline=std::move(next);
        }
        std::vector<int> ids;
        if(!pipeline->Draw(frame,ids,result.stage)){
            pipeline.reset();
            return result;
        }
        if(ids.size()==1&&ids[0]>0&&size_t(ids[0])<=frame.objects.size())
            result.id=frame.objects[ids[0]-1].id;
    }catch(...){pipeline.reset();result.stage="allocation";}
    return result;
}
bool Start(View& view,POINT pt,bool add){
    if(!gpuPick||!findById||hits.size()<2||job.valid()||view.uncertain)return false;
    try{
        // Shift the viewport, preserving projection and clipping, so the cursor
        // pixel is the sole sample of the private colour and depth targets.
        Seg::Frame frame{1,1,view.vp,view.rect,{}};
        frame.rect.left-=pt.x;frame.rect.top-=pt.y;
        Pending next{GetId(view.camera),add,GetTickCount64()+350,{}};
        if(!next.camera)return false;
        size_t budget=8*1024*1024;
        for(auto h:hits){
            auto& mesh=view.geometry.at(h.id).native;
            auto bytes=mesh.vertices.size()*sizeof(Vec3)+mesh.indices.size()*sizeof(uint32_t);
            if(bytes>budget)return false;
            budget-=bytes;
            next.identities.emplace_back(h.id,entities.at(h.id).generation);
            frame.objects.push_back({h.id,{},{},{},{},false,mesh,{}});
        }
        job=std::async(std::launch::async,Render,std::move(frame));
        request=std::move(next);
        if(!add)selected.clear();
        Report("正在核对重叠像素");
        return true;
    }catch(...){return false;}
}
bool Poll(bool cancel){
    if(!job.valid())return false;
    if(cancel&&request){
        request.reset();ForgetCandidates();Report("新操作已取消待处理的点选");Publish();
    }
    Result result;
    if(job.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
        try{result=job.get();}catch(...){result.stage="worker";}
    }else if(!request||GetTickCount64()<request->deadline)return false;
    else result.stage="timeout";
    if(!request)return false;
    auto pending=std::move(*request);
    request.reset();
    bool valid=GetId(Invoke(nullptr,g_cameraMain,nullptr))==pending.camera&&hits.size()==pending.identities.size();
    for(auto [id,gen]:pending.identities){
        auto it=entities.find(id);
        if(it==entities.end()||it->second.generation!=gen||it->second.locked||!it->second.root.get())valid=false;
    }
    if(!valid){
        ForgetCandidates();Report("相机或候选已失效，取消点选");
    }else{
        auto match=std::find_if(hits.begin(),hits.end(),[&](auto h){return h.id==result.id;});
        if(match!=hits.end())std::rotate(hits.begin(),match,match+1);
        Log("[Pick] pixel GPU id=%d stage=%s chosen=%d",result.id,result.stage.c_str(),hits.front().id);
        index=0;Choose(pending.add);
        if(!result.id)Report("GPU 未返回有效像素，使用 CPU 命中 #"+std::to_string(hits.front().id));
    }
    Publish();painted=0;
    return true;
}
void Stop(){
    request.reset();
    if(job.valid())job.wait();
    job={};pipeline.reset();
}
}
