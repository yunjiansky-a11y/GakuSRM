// Versioned, bounded, additive presets. Resolve paths again after every scene load.
namespace Studio {
using LayoutIndex=std::map<std::string,int>;
LayoutIndex IndexLayout(){
    LayoutIndex index;
    std::unordered_map<int,std::string> names;
    for(auto& [id,e]:entities){
        auto path=Copies::owned.contains(id)?Copies::Key(id):PathKey(e,names);
        if(path.empty())continue;
        auto [it,fresh]=index.emplace(path,id);
        if(!fresh)it->second=0;
    }
    return index;
}
void SaveLayout(int token){
    saveToken=token;savedPaths.clear();
    int rgb=-1;
    if(background){
        auto c=background->applied;
        rgb=(int(std::round(c.r*255))<<16)|(int(std::round(c.g*255))<<8)|int(std::round(c.b*255));
    }
    std::string out="L1;"+std::to_string(rgb)+";";
    int count=0;
    for(auto& [path,id]:IndexLayout()){
        if(!id)continue;
        auto& e=entities.at(id);
        std::string fields;
#ifdef GAKU_EDITOR27
        if(auto it=Editor::paints.find(id);it!=Editor::paints.end()&&it->second.renderer.get()==e.root.get())
            fields+="M,"+it->second.spec+",";
#endif
        if(e.hidden&&!e.autoHidden)fields+="H,";
        bool copy=path.starts_with("C");
        if(copy){
            auto t=Transform(e);
            if(!t)continue;
            std::string pose;
            for(int k=0;k<3;k++){
                Vec3 v{};
                if(!api.read[k]||!Value(t,api.read[k],v)||!Equal(v,v,k)){pose.clear();break;}
                pose+=std::to_string(k)+","+std::to_string(v.x)+","+std::to_string(v.y)+","+std::to_string(v.z)+",";
            }
            if(pose.empty())continue;
            fields+=pose;
        }
        auto it=props.find(id);
        if(!copy&&it!=props.end()&&it->second.transform.get()==Transform(e)){
            for(int k=0;k<3;k++){
                auto& f=it->second.fields[k];Vec3 value{};
                auto t=it->second.transform.get();
                if(!f.active||!t||!Value(t,api.read[k],value)||!Equal(value,f.last,k))continue;
                fields+=std::to_string(k)+","+std::to_string(value.x)+","+
                        std::to_string(value.y)+","+std::to_string(value.z)+",";
            }
        }
        if(fields.empty())continue;
        if(e.enabled&&!e.hidden)fields="V,"+fields;
        out+=path+":"+fields+";";++count;
        if(out.size()>60000){Report("布局超过 60 KB，原槽位未改动");return;}
    }
    if(!count&&rgb<0){Report("没有可保存的唯一道具或隐藏项");return;}
    savedPaths=std::move(out);
    Report("已读取布局 · "+std::to_string(count)+" 个对象");
}
struct LayoutItem {std::string paint;bool hide=false,show=false;std::optional<Vec3> values[3];};
bool ParseLayout(const std::string& data,int& rgb,std::map<std::string,LayoutItem>& records){
    if(data.size()>60000||!data.starts_with("L1;"))return false;
    const char* pos=data.data()+3;
    const char* end=data.data()+data.size();
    auto number=[&](auto& n,char delimiter){
        auto r=std::from_chars(pos,end,n);
        if(r.ec!=std::errc{}||r.ptr==end||*r.ptr!=delimiter||!std::isfinite(n))return false;
        pos=r.ptr+1;return true;
    };
    if(!number(rgb,';')||rgb< -1||rgb>0xffffff)return false;
    int copies=0;
    while(pos<end){
        auto start=pos;
        bool copy=*pos=='C';
        if(copy){
            ++pos;uint64_t slot=0;
            if(++copies>64||!number(slot,'-')||!slot)return false;
        }
        auto hexStart=pos;
        while(pos<end&&((*pos>='0'&&*pos<='9')||(*pos>='a'&&*pos<='f')))++pos;
        if(hexStart==pos||pos==end||*pos!=':'||(pos-hexStart)%2)return false;
        auto [it,fresh]=records.try_emplace(std::string(start,pos));
        if(!fresh)return false;
        auto& rec=it->second;
        ++pos;
        if(pos==end||*pos==';')return false;
        while(pos<end&&*pos!=';'){
            if(end-pos<2||pos[1]!=',')return false;
            char tag=*pos;pos+=2;
            if((tag=='H'||tag=='V')&&!rec.hide&&!rec.show){
                rec.hide=tag=='H';rec.show=tag=='V';continue;
            }
            if(tag=='M'&&rec.paint.empty()){
                int c,a,g,k;
                if(!number(c,',')||!number(a,',')||!number(g,',')||!number(k,',')||
                   unsigned(c)>0xffffff||unsigned(a)>100||unsigned(g)>0xffffff||unsigned(k)>800)return false;
                rec.paint=std::to_string(c)+","+std::to_string(a)+","+std::to_string(g)+","+std::to_string(k);
                continue;
            }
            int k=tag-'0';
            if(k<0||k>2||rec.values[k])return false;
            Vec3 v{};
            if(!number(v.x,',')||!number(v.y,',')||!number(v.z,','))return false;
            for(float n:{v.x,v.y,v.z})
                if(std::abs(n)>100000.f||(k==2&&(std::abs(n)<.001f||std::abs(n)>100.f)))return false;
            rec.values[k]=v;
        }
        if(pos==end||(copy&&(!rec.values[0]||!rec.values[1]||!rec.values[2])))return false;
        ++pos;
    }
    return rgb>=0||!records.empty();
}
void LoadLayout(const std::string& data,int mask){
    int rgb=-1;std::map<std::string,LayoutItem> records;
    if(!ParseLayout(data,rgb,records)){Report("布局格式无效，未修改场景");return;}
    auto index=IndexLayout();
    Batch batch;int skipped=0;
    for(auto& [path,rec]:records){
        auto found=index.find(path);
        if(found==index.end()&&path.starts_with("C")){
            auto source=index.find(path.substr(path.find('-')+1));
            if(source==index.end()||!source->second){++skipped;continue;}
            Vec3 pose[]={*rec.values[0],*rec.values[1],*rec.values[2]};
            int created=Copies::Make(source->second,path,pose,mask);
            if(!created){++skipped;continue;}
            auto& copy=entities.at(created);
            index[path]=created;
            if(rec.hide)Change(copy,false,mask);
            else batch.push_back({created,copy.generation,false});
            continue;
        }
        if(found==index.end()||!found->second){++skipped;continue;}
        int id=found->second;auto& e=entities.at(id);
        if(e.locked||!e.active){++skipped;continue;}
        for(int k=0;k<3;k++)if(rec.values[k]&&
           !Adjust("prop"+std::to_string(k)+"0=",id,&*rec.values[k],&batch))++skipped;
        if(rec.show&&e.hidden&&!e.autoHidden){
            if(Change(e,true,mask))batch.push_back({id,e.generation,false});
            else ++skipped;
        }
        if(rec.hide&&!e.hidden){
            if(Change(e,false,mask))batch.push_back({id,e.generation,true});
            else ++skipped;
        }
    }
    auto count=batch.size();Remember(std::move(batch));ForgetCandidates();hover=0;
    if(rgb>=0){
        if(!records.empty()&&std::none_of(records.begin(),records.end(),[&](auto& r){
            auto it=index.find(r.first);return it!=index.end()&&it->second;
        })){Report("布局与当前场景不匹配，未应用背景");return;}
        Photo("photoKeep",mask,rgb);
        if(!background||!Same(background->applied,Color{((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,1}))return;
    }
#ifdef GAKU_EDITOR27
    for(auto& [path,rec]:records)if(!rec.paint.empty()){
        auto it=index.find(path);
        if(it!=index.end()&&it->second&&Editor::PaintOne(it->second,rec.paint))++count;else ++skipped;
    }
#endif
    Report("布局已更改 "+std::to_string(count)+" 项，跳过 "+std::to_string(skipped)+(rgb>=0?" · 已应用底色":""));
}
}
