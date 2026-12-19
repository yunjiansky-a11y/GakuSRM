namespace PickerKeys {
GakuHotkeyService service{};
bool managed=false;
bool Allowed(){
    return g_api.ready&&GameWindow()&&!drag&&GetTickCount64()>=textInputUntil.load();
}
void Restore(void*){if(Allowed())Queue("restore",0);}
void Toggle(void*){if(Allowed())Queue(gameLine?"windowLine":"gameLine",0);}
const GakuHotkeyBinding bindings[]={
    {GAKU_SERVICE_VERSION,sizeof(GakuHotkeyBinding),"picker-restore","SRM 恢复拾取隐藏项",'8',GAKU_HOTKEY_MOD_CTRL,Restore,nullptr},
    {GAKU_SERVICE_VERSION,sizeof(GakuHotkeyBinding),"picker-outline","SRM 游戏内描边",'9',GAKU_HOTKEY_MOD_CTRL,Toggle,nullptr}
};
void Start(){
    if(!g_host||!g_host->queryService||g_host->queryService(g_host->hostContext,GAKU_SERVICE_HOTKEYS,
        GAKU_SERVICE_VERSION,sizeof(service),&service)!=GAKU_OK||
        !service.registerHotkey||!service.unregisterHotkey)return;
    managed=true;
    for(auto& b:bindings){
        auto result=service.registerHotkey(service.context,&b);
        Log("[Pick] hotkey %s status=%d",b.actionId,int(result));
    }
}
void Stop(){
    if(managed)for(auto& b:bindings)service.unregisterHotkey(service.context,b.actionId);
    managed=false;service={};
}
template<class F> unsigned Legacy(F down){
    if(managed)return 0;
    return (unsigned(down('8'))<<3)|(unsigned(down('9'))<<7);
}
}
