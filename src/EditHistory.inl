    struct Edit {
        int id;
        uint64_t generation;
        bool hidden,scenery=false;
        int kind=-1;
        Vec3 before{},after{};
        int transform=0,parent=0;
        uint64_t gesture=0;
    };
    using Batch=std::vector<Edit>;
    std::vector<Batch> undo,redo;
    bool (*replayTransform)(const Edit&,bool)=nullptr;
    uint64_t sequence=0,gesture=0;
    void Remember(Batch batch){
        if(batch.empty())return;
        redo.clear();
        if(batch.size()==1&&batch[0].gesture&&!undo.empty()&&undo.back().size()==1){
            auto& last=undo.back()[0];auto& next=batch[0];
            if(last.gesture==next.gesture&&last.id==next.id&&last.generation==next.generation&&
               last.kind==next.kind&&last.parent==next.parent&&last.transform==next.transform){
                last.after=next.after;
                if(last.before.x==last.after.x&&last.before.y==last.after.y&&last.before.z==last.after.z)undo.pop_back();
                return;
            }
        }
        if(undo.size()>=32)undo.erase(undo.begin());
        undo.push_back(std::move(batch));
    }
    void Replay(bool reverse,int mask){
        auto& from=reverse?undo:redo;
        auto& to=reverse?redo:undo;
        if(from.empty()){Report("没有可用记录");return;}
        Batch applied;
        for(auto edit:from.back()){
            auto it=entities.find(edit.id);
            if(it==entities.end()||it->second.generation!=edit.generation)continue;
            auto& e=it->second;
            if(edit.kind>=0){
                if(replayTransform&&replayTransform(edit,reverse))applied.push_back(edit);
                continue;
            }
            bool show=reverse?edit.hidden:!edit.hidden;
            if(e.hidden==show&&Change(e,show,mask,edit.scenery))applied.push_back(edit);
        }
        Report(std::string(reverse?"撤销 ":"重做 ")+std::to_string(applied.size())+"/"+std::to_string(from.back().size())+" 项");
        from.pop_back();
        if(!applied.empty())to.push_back(std::move(applied));
    }
