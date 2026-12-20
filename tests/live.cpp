// Run the actual Live scanner against a small managed-call fixture.
#include <bits/stdc++.h>
std::map<std::string,std::pair<std::string,std::string>> g_nameMap;
#include "../src/LiveNames.inl"

int object, transform, parent, actor, group, other, missing, fast, slow, ownerMethod;
void *g_parent=&parent, *g_getTransform=&transform;
std::map<void*,void*> hierarchy;
struct Array { uintptr_t header[4]; void* items[2]; } fixture{{},{nullptr,&actor}};
struct Api {
    void* findAll=&slow;
    void* classFromName(void*,const char*,const char* name) {
        return !strcmp(name,"CampusActorController") ? &actor : nullptr;
    }
    void* classType(void* p) { return p; }
    void* typeObject(void* p) { return p; }
    uintptr_t arrayLength(void*) { return 2; }
} g_api;
void Log(const char*,...) {}
bool unavailable=false;
void* Invoke(void* target,void* method,void** args) {
    if (method==g_parent) return hierarchy[target];
    if (method==&fast) return nullptr;
    if (method==&slow) {
        assert(!target && args[0]==&actor && *static_cast<bool*>(args[1]));
        return unavailable ? nullptr : &fixture;
    }
    if (method==&ownerMethod && target==&actor) return &object;
    if (method==g_getTransform && target==&object) return &transform;
    return nullptr;
}
#include "../src/LiveScene.inl"
int main() {
    using namespace LiveScene;
    static_assert(std::size(markers)==21);
    owner=&ownerMethod;
    findUnsorted=&fast;
    BindImage("campus-submodule.Runtime.dll",&object);
    hierarchy[&transform]=&group;
    hierarchy[&other]=&transform;
    Scan s;
    s.Collect();
    assert(s.owners.contains(&object) && s.roots.size()==1);
    assert(s.Describe(&transform).role==Role::Actor && s.Describe(&transform).protect);
    assert(s.Describe(&group).protect && s.Describe(&other).protect);
    assert(!s.Describe(&missing).protect);
    int stage, prop, timeline, receiver, device;
    hierarchy[&stage]=&group;
    hierarchy[&prop]=&stage;
    hierarchy[&receiver]=&stage;
    hierarchy[&device]=&receiver;
    s.Add(&stage,Role::Stage);
    s.Add(&receiver,Role::Equipment);
    assert(s.Describe(&group).role==Role::Mixed && s.Describe(&group).protect);
    assert(s.Describe(&prop).role==Role::Stage && !s.Describe(&prop).protect);
    assert(s.Describe(&device).role==Role::Equipment && s.Describe(&device).protect);
    s.Add(&timeline,Role::Live);
    assert(s.Describe(&timeline).protect);
    unavailable=true;
    Scan next;
    next.Collect();
    assert(next.roots.empty() && !next.Describe(&transform).protect);
    hierarchy[&missing]=&missing;
    next.Add(&missing,Role::Camera);
    assert(next.Describe(&missing).protect);
    bool listed=false;
    assert(LiveNames::Lookup("MasterTimeline (Clone) Variant",&listed)->second=="演出主时间线" && listed);
    g_nameMap["MasterTimeline"]={"自定义","我的时间线"};
    assert(LiveNames::Lookup("MasterTimeline(Clone)")->second=="我的时间线");
    g_nameMap["MasterTimeline(Clone)"]={"用户","优先"};
    assert(LiveNames::Lookup("MasterTimeline(Clone)")->second=="优先");
    assert(!LiveNames::Lookup("未收录",&listed) && !listed);
}
