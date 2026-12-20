namespace PickerKeys {
GakuHotkeyService service{};
bool managed=false;
int bindingsVK[10]={0x14a,0x148,0x138,0x14b,0x14c,0x139,0x15a,0x159,0x130,0x144};
std::atomic<bool> useRestore=true,useOutline=true;
std::atomic<unsigned> registrationFailures{};
unsigned Warnings(){
    return registrationFailures.load()&((useRestore?1u:0u)|(useOutline?2u:0u));
}
bool Configure(const std::string& keys){
    if(keys.size()!=10&&keys.size()!=30)return false;
    std::set<int> used;int next[10]{};
    for(int i=0;i<10;i++){
        int code=0;
        if(keys.size()==10)code=keys[i]=='-'?0:256+int(keys[i]);
        else{
            auto p=keys.data()+3*i;
            auto result=std::from_chars(p,p+3,code,16);
            if(result.ec!=std::errc{}||result.ptr!=p+3)return false;
        }
        if(!code)continue;
        int v=code&255;
        if(v==112||v==108||code<0||code>0x7ff||!((v>='A'&&v<='Z')||(v>='0'&&v<='9')||(v>=96&&v<=123))||
           code==0x155||code==0x14f||code==0x473||(code==0x138&&i!=2)||(code==0x139&&i!=5)||
           !used.insert(code).second)return false;
        next[i]=code;
    }
    std::copy(next,next+10,bindingsVK);
    useRestore=next[2]==0x138;useOutline=next[5]==0x139;return true;
}
template<class F> unsigned Read(F down,int mods=1){
    unsigned result=0;
    for(int i=0;i<10;i++){
        int key=bindingsVK[i];
        if(!key||key/256!=mods||(managed&&(key==0x138||key==0x139)))continue;
        if(down(key&255))result|=1u<<(i<3?i+1:i+2);
    }
    if(!result&&mods==3&&bindingsVK[6]==0x15a&&bindingsVK[7]==0x159&&down('Z'))result=512;
    return result;
}
bool Allowed(){
    return g_api.ready&&GameWindow()&&!drag&&GetTickCount64()>=textInputUntil.load();
}
void Restore(void*){if(useRestore&&Allowed())Queue("restore",0);}
void Toggle(void*){if(useOutline&&Allowed())Queue(gameLine?"windowLine":"gameLine",0);}
const GakuHotkeyBinding bindings[]={
    {GAKU_SERVICE_VERSION,sizeof(GakuHotkeyBinding),"picker-restore","SRM 恢复拾取隐藏项",'8',GAKU_HOTKEY_MOD_CTRL,Restore,nullptr},
    {GAKU_SERVICE_VERSION,sizeof(GakuHotkeyBinding),"picker-outline","SRM 游戏内描边",'9',GAKU_HOTKEY_MOD_CTRL,Toggle,nullptr}
};
void Start(){
    if(!g_host||!g_host->queryService||g_host->queryService(g_host->hostContext,GAKU_SERVICE_HOTKEYS,
        GAKU_SERVICE_VERSION,sizeof(service),&service)!=GAKU_OK||
        !service.registerHotkey||!service.unregisterHotkey)return;
    managed=true;registrationFailures=0;
    for(auto& b:bindings){
        auto result=service.registerHotkey(service.context,&b);
        if(result!=GAKU_OK)registrationFailures.fetch_or(b.virtualKey=='8'?1u:2u);
        Log("[Pick] hotkey %s status=%d",b.actionId,int(result));
    }
}
void Stop(){
    if(managed)for(auto& b:bindings)service.unregisterHotkey(service.context,b.actionId);
    managed=false;service={};registrationFailures=0;
}
template<class F> unsigned Legacy(F down){
    if(managed)return 0;
    return (unsigned(down('8'))<<3)|(unsigned(down('9'))<<7);
}
}
