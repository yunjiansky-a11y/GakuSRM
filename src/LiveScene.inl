// Component table adapted from storyxy3/GakuSRM PR #1 (9e88651).
// Only IL2CPP class metadata persists. All Unity references below are scan-local.
namespace LiveScene {
    enum class Role { Unknown, Actor, Equipment, Stage, Monitor, Effect, Audience, Camera, Light, Live, Mixed };
    struct Marker {
        const char *image, *ns, *name;
        Role role;
        void* klass = nullptr;
    };
    static Marker markers[] = {
        {"campus-submodule.Runtime.dll", "Campus.Common", "CampusActorController", Role::Actor},
        {"campus-submodule.Runtime.dll", "Campus.Common", "CampusVirtualActorController", Role::Actor},
        {"campus-submodule.Runtime.dll", "Campus.Common.Live", "CampusLiveActor", Role::Actor},
        {"campus-submodule.Runtime.dll", "Campus.Common", "CampusActorLayout", Role::Actor},
        {"campus-submodule.Runtime.dll", "Campus.Live.Equipment", "LiveEquipmentReceiver", Role::Equipment},
        {"campus-submodule.Runtime.dll", "Campus.Live.Equipment", "LiveEquipmentController", Role::Equipment},
        {"campus-submodule.Runtime.dll", "Campus.Common.Live", "CampusLiveEnvironment", Role::Stage},
        {"campus-submodule.Runtime.dll", "CanvasRT", "CanvasRenderTexture", Role::Monitor},
        {"campus-submodule.Runtime.dll", "Campus.Common.Live", "CampusLiveTimelineController", Role::Live},
        {"campus-submodule.Runtime.dll", "Campus.Crowd", "CrowdVolume", Role::Audience},
        {"campus-submodule.Runtime.dll", "Campus.Crowd", "CrowdOcclusionVolume", Role::Audience},
        {"campus-submodule.Runtime.dll", "Campus.MobAudience", "MobAudiencePenlightController", Role::Audience},
        {"campus-submodule.Runtime.dll", "Campus.AudiencePenlight", "AudiencePenlightComponent", Role::Audience},
        {"campus-submodule.Runtime.dll", "Campus.AudiencePenlight", "AudiencePenlightVolume", Role::Audience},
        {"UnityEngine.ParticleSystemModule.dll", "UnityEngine", "ParticleSystem", Role::Effect},
        {"Unity.RenderPipelines.Core.Runtime.dll", "UnityEngine.Rendering", "Volume", Role::Effect},
        {"ProFlare.Runtime.dll", "", "ProFlare", Role::Effect},
        {"UnityEngine.CoreModule.dll", "UnityEngine", "Camera", Role::Camera},
        {"Cinemachine.dll", "Cinemachine", "CinemachineVirtualCameraBase", Role::Camera},
        {"UnityEngine.CoreModule.dll", "UnityEngine", "Light", Role::Light},
        {"campus-submodule.Runtime.dll", "Campus.DecalLight", "CampusDecalLight", Role::Light},
    };
    static void *owner = nullptr, *findUnsorted = nullptr;

    void BindImage(const char* name, void* image) {
        for (auto& m : markers)
            if (!strcmp(name,m.image)) m.klass = g_api.classFromName(image,m.ns,m.name);
    }
    const char* Category(Role r) {
        switch (r) {
            case Role::Actor: return "人物";
            case Role::Equipment: return "演出/设备";
            case Role::Stage: case Role::Monitor: return "演出/舞台";
            case Role::Effect: return "特效";
            case Role::Audience: return "观众";
            case Role::Camera: return "相机";
            case Role::Light: return "光影";
            case Role::Live: return "演出/控制";
            default: return nullptr;
        }
    }

    struct Node {
        Role role = Role::Unknown;
        bool protect = false;
    };
    struct Scan {
        std::unordered_map<void*,Role> roots, groups;
        std::set<void*> owners;
        std::unordered_map<void*,void*> parents;
        void* Parent(void* tr) {
            if (!tr) return nullptr;
            auto [it, fresh] = parents.try_emplace(tr);
            if (fresh) it->second = Invoke(tr,g_parent,nullptr);
            return it->second;
        }
        void Add(void* tr, Role role) {
            if (!tr) return;
            // Preserve marker priority on objects with several components.
            if (!roots.try_emplace(tr,role).second) return;
            for (int depth=0; tr && depth<64; ++depth) {
                tr = Parent(tr);
                if (!tr) break;
                auto [it, fresh] = groups.try_emplace(tr,role);
                if (!fresh && it->second != role) it->second = Role::Mixed;
            }
        }
        Node Describe(void* tr) {
            Node out;
            if (!tr || roots.empty()) return out;
            if (auto i=roots.find(tr); i!=roots.end()) out={i->second,true};
            else if (auto j=groups.find(tr); j!=groups.end()) out={j->second,true};
            for (int depth=0; tr && depth<64; ++depth) {
                tr = Parent(tr);
                auto it = roots.find(tr);
                if (it==roots.end() || it->second==Role::Live) continue;
                if (out.role==Role::Unknown) out.role=it->second;
                if (it->second!=Role::Stage) out.protect=true;
            }
            return out;
        }
        void Collect() {
            if (!owner || !g_parent || !g_getTransform) return;
            int resolved=0, scanned=0;
            for (const auto& m : markers) {
                if (!m.klass) continue;
                ++resolved;
                auto raw = g_api.classType(m.klass);
                void* type = raw ? g_api.typeObject(raw) : nullptr;
                if (!type) continue;
                int inactive=1, order=0;
                void* args[]={type,&inactive,&order};
                void* array = findUnsorted ? Invoke(nullptr,findUnsorted,args) : nullptr;
                if (!array) {
                    bool include=true;
                    void* fallback[]={type,&include};
                    array = Invoke(nullptr,g_api.findAll,fallback);
                }
                if (!array) continue;
                ++scanned;
                auto data = reinterpret_cast<void**>(static_cast<char*>(array)+0x20);
                const auto count = g_api.arrayLength(array);
                for (uintptr_t i=0; i<count; ++i) {
                    auto go = data[i] ? Invoke(data[i],owner,nullptr) : nullptr;
                    if (go) {
                        auto tr = Invoke(go,g_getTransform,nullptr);
                        if (tr) owners.insert(go);
                        Add(tr,m.role);
                    }
                }
            }
            static int previous=-1;
            if (previous!=scanned) {
                Log("[SRM] Live components resolved=%d scanned=%d roots=%zu",resolved,scanned,roots.size());
                previous=scanned;
            }
        }
    };
}
