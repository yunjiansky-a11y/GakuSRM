// Live labels adapted from storyxy3, GakuSRM PR #1 (9e88651).
namespace LiveNames {
    using Entry = std::pair<std::string,std::string>;
    inline const Entry* Lookup(const std::string& name, bool* listed=nullptr) {
        static const std::unordered_map<std::string,Entry> defaults = {
            {"LiveEnvironment",{"演出/舞台","舞台环境绑定"}},
            {"stg-parts",{"演出/舞台","舞台与观众席部件"}},
            {"cmn-parts",{"演出/舞台","公共场景部件"}},
            {"liveparts",{"演出/舞台","演出场景部件"}},
            {"livestg-ttmr001_liveparts",{"演出/舞台","舞台演出部件"}},
            {"mdl_env_stg-parts_livestg-ttmr001-00",{"演出/舞台","主舞台"}},
            {"mdl_env_stg-parts_livestg-ttmr001-00_truss",{"演出/舞台","舞台桁架"}},
            {"auditorium-00-000",{"演出/舞台","观众席区 00"}},
            {"auditorium-01-000",{"演出/舞台","观众席区 01"}},
            {"Geo_auditorium_00_seat",{"演出/舞台","观众席座椅"}},
            {"Geo_stageside",{"演出/舞台","舞台侧面"}},
            {"Geo_monitorwakuL",{"演出/舞台","左侧屏幕边框"}},
            {"Geo_monitorwakuR",{"演出/舞台","右侧屏幕边框"}},
            {"Monitor",{"演出/舞台","舞台大屏渲染"}},
            {"Video Player",{"演出/舞台","大屏视频播放器"}},
            {"Lighting&PostEffects",{"光影","舞台光照与后处理"}},
            {"GILight",{"光影","舞台全局光照"}},
            {"Global Light Probe",{"光影","全局光照探针"}},
            {"Planar Reflection",{"光影","舞台平面反射"}},
            {"Reflection Probe",{"光影","反射探针"}},
            {"ToonLight_Common",{"光影","通用角色灯光参数"}},
            {"RealLight",{"光影","场景实时灯光"}},
            {"DecoLight",{"光影","装饰灯组"}},
            {"EquipmentReceiver",{"演出/设备","舞台设备接收器"}},
            {"EquipmentController",{"演出/设备","舞台设备时间线控制器"}},
            {"Directional Light",{"光影","平行光"}},
            {"Gobo",{"光影","灯光投影图案"}},
            {"MasterTimeline",{"演出/控制","演出主时间线"}},
            {"AudioGroup",{"演出/控制","演出音频组"}},
            {"CameraRoot",{"相机","镜头虚拟相机组"}},
            {"ActorLayout",{"人物","角色站位与朝向"}},
            {"VirtualActor_00",{"人物","角色 00 时间线代理"}},
            {"Crowd",{"观众","实例化观众组"}},
            {"Mob",{"观众","近景群演组"}},
            {"AudiencePenlight",{"观众","观众荧光棒颜色控制"}},
            {"PostEffect",{"特效","演出后处理组"}},
            {"PostEffect_Common",{"特效","舞台通用后处理"}},
            {"LensFlare",{"特效","镜头光晕组"}},
            {"LightMap",{"特效","镜头烘焙光照调节组"}},
            {"FocusPoint",{"特效","镜头对焦目标组"}},
            {"ParticleSystem",{"特效","演出粒子组"}},
            {"dust_stage",{"特效","舞台浮尘"}},
            {"fog",{"特效","舞台烟雾粒子"}},
            {"ribbon_cannon",{"特效","彩带炮"}},
            {"ribbon_fall",{"特效","飘落彩带"}},
            {"fire_gerb",{"特效","喷泉烟火"}},
            {"sweat",{"特效","角色汗滴"}},
        };
        auto base = name.substr(0,name.find(" Variant"));
        if (base.ends_with("(Clone)")) base.resize(base.size()-7);
        while (!base.empty() && base.back()==' ') base.pop_back();
        auto it = defaults.find(base);
        if (listed) *listed = it != defaults.end();
        auto user = g_nameMap.find(name);
        if (user != g_nameMap.end()) return &user->second;
        if (base != name) {
            user = g_nameMap.find(base);
            if (user != g_nameMap.end()) return &user->second;
        }
        return it == defaults.end() ? nullptr : &it->second;
    }
}
