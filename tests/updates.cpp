#include <bits/stdc++.h>
using DWORD=unsigned int;
using ULONGLONG=unsigned long long;
using INT_PTR=intptr_t;
using HINTERNET=void*;
enum {WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,INTERNET_DEFAULT_HTTPS_PORT,WINHTTP_FLAG_SECURE,WINHTTP_OPTION_REDIRECT_POLICY_NEVER,
      WINHTTP_OPTION_REDIRECT_POLICY,WINHTTP_QUERY_STATUS_CODE,WINHTTP_QUERY_FLAG_NUMBER,SW_SHOWNORMAL};
constexpr auto WINHTTP_NO_PROXY_NAME=nullptr, WINHTTP_NO_PROXY_BYPASS=nullptr, WINHTTP_NO_REFERER=nullptr,
    WINHTTP_DEFAULT_ACCEPT_TYPES=nullptr,WINHTTP_HEADER_NAME_BY_INDEX=nullptr,WINHTTP_NO_HEADER_INDEX=nullptr;
int handles=0;DWORD status=200;
std::string data;
std::wstring url,path;
size_t offset=0;
ULONGLONG clockMs=1000;
ULONGLONG GetTickCount64(){return clockMs;}
void* make(){handles++;return &handles;}
void WinHttpCloseHandle(void*){handles--;}
void* WinHttpOpen(...){return make();}
bool WinHttpSetTimeouts(...){return true;}
void* WinHttpConnect(void*,const wchar_t* host,int port,int){
    assert(std::wstring(host)==L"api.github.com"&&port==INTERNET_DEFAULT_HTTPS_PORT);return make();
}
void* WinHttpOpenRequest(void*,const wchar_t* verb,const wchar_t* uri,void*,void*,void*,int flag){
    assert(std::wstring(verb)==L"GET"&&flag==WINHTTP_FLAG_SECURE);path=uri;offset=0;return make();
}
bool WinHttpSetOption(...){return true;}
bool WinHttpSendRequest(...){return true;}
bool WinHttpReceiveResponse(...){return true;}
bool WinHttpQueryHeaders(void*,int,void*,DWORD* code,DWORD*,void*){*code=status;return true;}
bool WinHttpReadData(void*,char* out,DWORD cap,DWORD* got){
    *got=std::min<size_t>(cap,data.size()-offset);memcpy(out,data.data()+offset,*got);offset+=*got;return true;
}
void* ShellExecuteW(void*,const wchar_t*,const wchar_t* target,void*,void*,int){url=target;return reinterpret_cast<void*>(33);}
#include "../src/Updates.inl"
int main(){
    using namespace Updates;
    auto get=[](long long id){
        for(int i=0;i<1000;i++){
            auto r=Read(id,0);
            if(r.find("pending")==std::string::npos)return r;
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        std::abort();
    };
    data=std::string(16384,'x')+"Z";
    assert(Start(10,false)&&!Start(11,true));
    assert(get(10).find("\"more\":true")!=std::string::npos&&path.ends_with(L"/latest")&&!handles);
    assert(Read(10,16384).find("5a")!=std::string::npos&&Read(11,0).find("409")!=std::string::npos&&Read(10,-1).find("409")!=std::string::npos);
    clockMs+=6000;status=429;assert(Start(11,true)&&get(11).find("429")!=std::string::npos&&path.ends_with(L"per_page=20")&&!handles);
    clockMs+=6000;status=200;data.resize(1048577);assert(Start(12,false)&&get(12).find("413")!=std::string::npos&&!handles);
    assert(!Open("v1/../../foo")&&!Open("https://example.org")&&Open("v0.4.1-preview.12"));
    assert(url==L"https://github.com/yunjiansky-a11y/GakuSRM/releases/tag/v0.4.1-preview.12");
    Stop();clockMs+=6000;assert(!Start(13,true));
    puts("PASS mocked WinHTTP host, release feeds, throttling, size limit, chunks, tag URL and shutdown");
}
