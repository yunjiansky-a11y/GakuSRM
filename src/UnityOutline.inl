namespace GameLine {
bool blocked=false;
bool Call(void* obj,void* m,void** args=nullptr){
    bool ok=false;Invoke(obj,m,args,&ok);return ok;
}
bool One(void* obj,void* m,void* arg){
    void* args[]={arg};return Call(obj,m,args);
}
void Fail(const char* step){
    blocked=true;
    lineInfo=std::string("实体描边已暂停，点击实体描边重试，未启用外部浮层 · ")+step;
    Report(lineInfo);
    Publish();
}
template<class T>
bool Upload(void* m,void* setter,void* type,const std::vector<T>& src){
    auto a=g_api.arrayNew(type,src.size());
    if(!a)return false;
    memcpy(static_cast<char*>(a)+0x20,src.data(),src.size()*sizeof(T));
    return One(m,setter,a);
}
}
