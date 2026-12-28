#include "pengvin_mod.h"
#include "hunts.h"
#include <cassert>
#include <cstdio>
#include <dlfcn.h>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
struct Button { pengvin_config_button_fn press; uintptr_t id; };
std::vector<Button> buttons;
bool styles[3]{};
pengvin_native_pre_fn observe{};
unsigned attached=0;
std::unordered_set<uint32_t> scans;
pengvin_save_watcher_t watcher{};
bool active=true,mission=false,fail=false,unknown=false;
unsigned writes=0;
std::string last;
bool invoke(uint64_t id,const uint64_t* args,size_t n,uint64_t* result,size_t) {
    *result=0;
    if (id==hunts::visible) { *result=1; return true; }
    if (id==hunts::switching || id==hunts::cutscene) return true;
    assert(n>0);
    auto key=args[0];
    for (const auto& hunt:hunts::list) {
        if (key==hunt.category && (id==hunts::total || id==hunts::progress)) {
            assert(n==2 && args[1]==0);
            for (unsigned i=0;i<hunt.count;++i)
                *result+=id==hunts::total || scans.count(hunt.items[i]);
            return true;
        }
        for (unsigned i=0;i<hunt.count;++i) {
            if (key!=hunt.items[i]) continue;
            if (id==hunts::category) *result=unknown && i==hunt.count-1 ? 0 : hunt.category;
            else if (id==hunts::found) *result=scans.count(key);
            else {
                assert(id==hunts::record && n==2 && args[1]==1 && !scans.count(key));
                if (fail) return false;
                ++writes;
                scans.insert(key);
            }
            return true;
        }
    }
    assert(false);
    return false;
}
}
int main() {
    auto lib=dlopen("../libmissables.so",RTLD_NOW|RTLD_LOCAL);
    assert(lib);
    auto entry=reinterpret_cast<pengvin_mod_entry_fn>(dlsym(lib,"pengvin_mod_entry"));
    assert(entry);
    pengvin_host_api_t h{};
    pengvin_mod_callbacks_t cb{};
    h.size=sizeof h;
    h.abi_version=1;
    h.title_base=0x140000000;
    h.title_image_size=0xb06d000;
    cb.size=sizeof cb;
    h.log=[](uintptr_t,pengvin_log_level_t,pengvin_utf8_t text){
        last.assign(reinterpret_cast<const char*>(text.data),text.len);
    };
    h.config.register_bool=[](uintptr_t,pengvin_utf8_t key,pengvin_utf8_t,pengvin_utf8_t,bool,
        pengvin_config_bool_fn,uintptr_t)->uint32_t{std::string name(reinterpret_cast<const char*>(key.data),key.len);
        if (name=="jason_hair") return 3;
        if (name=="lucia_hair") return 4;
        if (name=="lucia_makeup") return 5;
        return name=="enabled"?1:2;};
    h.config.get_bool=[](uintptr_t,uint32_t id){return id>=3 ? styles[id-3] : id==1 && active;};
    h.config.register_button=[](uintptr_t,pengvin_utf8_t,pengvin_utf8_t,pengvin_utf8_t,
        pengvin_config_button_fn fn,uintptr_t id)->uint32_t{
        buttons.push_back({fn,id});
        return 3+id;
    };
    h.config.set_bool=[](uintptr_t,uint32_t id,bool v){styles[id-3]=v;return true;};
    h.native_watch.watch=[](uintptr_t,const pengvin_native_watch_desc_t* desc)->uint64_t {
        assert(desc->hash==0x49FBF18A3B499F38 || desc->hash==0x8A50F6947A775EB4);
        observe=desc->pre;
        return ++attached;
    };
    h.native_watch.unwatch=[](uintptr_t,uint64_t){--attached;return true;};
    h.saves.watch=[](uintptr_t,const pengvin_save_watcher_t* w,uintptr_t)->uint64_t{watcher=*w;return 1;};
    h.saves.unwatch=[](uintptr_t,uint64_t){return true;};
    h.memory.read=[](uintptr_t,uint8_t* out,size_t){*out=mission;return true;};
    h.natives.invoke=invoke;
    h.natives.on_script_thread=[](){return true;};
    assert(!entry(&h,&cb));
    h.title_timestamp=1794606036;
    assert(entry(&h,&cb) && buttons.size()==5);
    auto press=[](unsigned i){buttons.at(i).press(buttons.at(i).id,i+3);};
    auto run=[&](unsigned frames=150){
        for(unsigned i=0;i<frames;++i) {
            auto before=writes;
            cb.tick(0,i,0.016,true);
            assert(writes-before<=1);
        }
    };
    run();
    active=false;press(0);run();active=true;
    mission=true;press(0);run();mission=false;
    unknown=true;press(0);run();unknown=false;
    fail=true;press(0);run();fail=false;
    press(0);cb.tick(0,0,0.016,false);run();
    assert(!writes);
    press(0);run(20);
    assert(writes==6);
    watcher.on_read_begins(0,PENGVIN_UTF8_LIT("SARC0004"));
    run();
    assert(writes==6);
    press(0);press(1);run();
    assert(writes==112 && last.find("112/112")!=std::string::npos);
    press(0);run();assert(writes==112);
    press(1);run();assert(writes==115);
    press(2);run();assert(writes==119);
    scans.insert(hunts::murals[2]);
    press(3);run();assert(writes==123 && last.find("5/5")!=std::string::npos);
    press(3);run();assert(writes==123);
    press(4);run();assert(writes==138 && last.find("15/15")!=std::string::npos);
    assert(!attached);
    styles[0]=true;
    run(1);
    assert(attached==2 && observe);
    uint64_t args[]={0x684bd597,0}, result=0;
    assert(observe(0,0,args,2,&result) && result==1);
    args[0]=0x69d7cbbd;
    assert(!observe(0,0,args,2,&result));
    styles[1]=true;run(1);
    assert(observe(0,0,args,2,&result));
    args[0]=0x6a1e2fa5;
    assert(!observe(0,0,args,2,&result));
    active=false;run(1);assert(!attached);
    cb.shutdown(0);
    dlclose(lib);
    puts("PASS: individual hunts, no automatic grants, interruption, safety guards, resume and duplicate checks");
}
