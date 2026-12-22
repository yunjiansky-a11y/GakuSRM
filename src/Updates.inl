// The WebView cannot supply a host, URL, local command or arbitrary request headers.
namespace Updates {
struct WinHttpApi {
    decltype(&WinHttpOpen) open{};
    decltype(&WinHttpSetTimeouts) setTimeouts{};
    decltype(&WinHttpConnect) connect{};
    decltype(&WinHttpOpenRequest) openRequest{};
    decltype(&WinHttpSetOption) setOption{};
    decltype(&WinHttpSendRequest) sendRequest{};
    decltype(&WinHttpReceiveResponse) receiveResponse{};
    decltype(&WinHttpQueryHeaders) queryHeaders{};
    decltype(&WinHttpReadData) readData{};
    decltype(&WinHttpCloseHandle) closeHandle{};
    WinHttpApi(){
        HMODULE module=LoadLibraryW(L"winhttp.dll");
        if(!module)return;
        open=reinterpret_cast<decltype(open)>(GetProcAddress(module,"WinHttpOpen"));
        setTimeouts=reinterpret_cast<decltype(setTimeouts)>(GetProcAddress(module,"WinHttpSetTimeouts"));
        connect=reinterpret_cast<decltype(connect)>(GetProcAddress(module,"WinHttpConnect"));
        openRequest=reinterpret_cast<decltype(openRequest)>(GetProcAddress(module,"WinHttpOpenRequest"));
        setOption=reinterpret_cast<decltype(setOption)>(GetProcAddress(module,"WinHttpSetOption"));
        sendRequest=reinterpret_cast<decltype(sendRequest)>(GetProcAddress(module,"WinHttpSendRequest"));
        receiveResponse=reinterpret_cast<decltype(receiveResponse)>(GetProcAddress(module,"WinHttpReceiveResponse"));
        queryHeaders=reinterpret_cast<decltype(queryHeaders)>(GetProcAddress(module,"WinHttpQueryHeaders"));
        readData=reinterpret_cast<decltype(readData)>(GetProcAddress(module,"WinHttpReadData"));
        closeHandle=reinterpret_cast<decltype(closeHandle)>(GetProcAddress(module,"WinHttpCloseHandle"));
    }
    bool ready()const{return open&&setTimeouts&&connect&&openRequest&&setOption&&sendRequest&&
        receiveResponse&&queryHeaders&&readData&&closeHandle;}
};
WinHttpApi& W(){static WinHttpApi api;return api;}
struct Http {
    HINTERNET h;
    ~Http(){if(h&&W().closeHandle)W().closeHandle(h);}
};
struct Result {int code=0;std::string body;};
std::atomic<bool> stopping{};
Result Fetch(bool preview){
    auto& w=W();
    if(!w.ready())return {};
    Http session{w.open(L"GakuSRM-UpdateCheck",WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
        WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if(!session.h||!w.setTimeouts(session.h,3000,3000,4000,4000))return {};
    Http host{w.connect(session.h,L"api.github.com",INTERNET_DEFAULT_HTTPS_PORT,0)};
    if(!host.h||stopping)return {};
    auto path=preview?L"/repos/yunjiansky-a11y/GakuSRM/releases?per_page=20":
                      L"/repos/yunjiansky-a11y/GakuSRM/releases/latest";
    Http req{w.openRequest(host.h,L"GET",path,nullptr,WINHTTP_NO_REFERER,
              WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE)};
    DWORD policy=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    if(!req.h||!w.setOption(req.h,WINHTTP_OPTION_REDIRECT_POLICY,&policy,sizeof policy)||
       !w.sendRequest(req.h,L"Accept: application/vnd.github+json\r\n",DWORD(-1),nullptr,0,0,0)||
       stopping||!w.receiveResponse(req.h,nullptr))return {};
    DWORD code=0,len=sizeof code;
    if(!w.queryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
        WINHTTP_HEADER_NAME_BY_INDEX,&code,&len,WINHTTP_NO_HEADER_INDEX))return {};
    if(code!=200)return {int(code),{}};
    Result out{200,{}};
    auto until=GetTickCount64()+8000;
    while(!stopping&&GetTickCount64()<until){
        char buf[16384];DWORD got=0;
        if(!w.readData(req.h,buf,sizeof buf,&got))return {};
        if(!got)return out;
        if(out.body.size()+got>1024*1024)return {413,{}};
        out.body.append(buf,got);
    }
    return {};
}
std::mutex gate;
std::future<Result> task;
Result result;
long long token=0;
ULONGLONG started=0;
void Stop(){
    stopping=true;
    std::lock_guard lock(gate);
    if(task.valid())task.wait();
}
bool Start(long long id,bool preview){
    std::lock_guard lock(gate);
    auto now=GetTickCount64();
    if(stopping||id<=0||(token&&now-started<5000))return false;
    if(task.valid()&&task.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return false;
    try{task=std::async(std::launch::async,Fetch,preview);}
    catch(...){return false;}
    started=now;token=id;result={};return true;
}
std::string Read(long long id,long long offset){
    std::lock_guard lock(gate);
    if(!token||id!=token||offset<0)return R"({"code":409})";
    if(task.valid()){
        if(task.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return R"({"pending":true})";
        try{result=task.get();}catch(...){result={};}
    }
    if(result.code!=200)return "{\"code\":"+std::to_string(result.code)+"}";
    if(size_t(offset)>result.body.size())return R"({"code":400})";
    // Hex keeps chunk boundaries independent of UTF-8 and untrusted JSON.
    std::string hex;
    size_t end=std::min(result.body.size(),size_t(offset)+16384);
    for(size_t i=offset;i<end;i++){
        constexpr char digits[]="0123456789abcdef";
        unsigned char c=result.body[i];hex+=digits[c>>4];hex+=digits[c&15];
    }
    return "{\"code\":200,\"more\":"+std::string(end<result.body.size()?"true":"false")+",\"data\":\""+hex+"\"}";
}
bool Open(const std::string& tag){
    if(tag.size()>64||tag.find_first_not_of("v0123456789.-preview")!=std::string::npos||
       (!tag.empty()&&tag.find_first_of("0123456789")==std::string::npos))return false;
    std::wstring url=L"https://github.com/yunjiansky-a11y/GakuSRM/releases";
    if(!tag.empty())url+=L"/tag/"+std::wstring(tag.begin(),tag.end());
    static auto shellExecute=[](){
        HMODULE module=LoadLibraryW(L"shell32.dll");
        return module?reinterpret_cast<decltype(&ShellExecuteW)>(GetProcAddress(module,"ShellExecuteW")):nullptr;
    }();
    return shellExecute && reinterpret_cast<INT_PTR>(shellExecute(nullptr,L"open",url.c_str(),nullptr,nullptr,SW_SHOWNORMAL))>32;
}
}
