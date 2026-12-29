#include "pengvin_mod.h"
#include "hunts.h"
#include "collab.h"
#include <cstring>
#include <cassert>
#include <cstdio>
#include <dlfcn.h>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
struct Button { pengvin_config_button_fn press; uintptr_t id; };
std::vector<Button> buttons;
bool styles[3]{}, prepare{};
pengvin_native_post_fn postRead{};
pengvin_native_pre_fn observe{};
unsigned attached=0;
std::unordered_set<uint32_t> scans;
pengvin_save_watcher_t watcher{};
bool active=true,mission=false,fail=false,unknown=false;
unsigned writes=0;
std::string last;
uint32_t chapterId=collab::chapter3;
collab::Window window{{{0x2cb5862c,0},{0xf3c01442,0}},{{collab::ids[0],0}},{{0xfe801bf5,0},{0xc321696e,0}}};
collab::Objective objectives[512]{};
unsigned postWrites=0;
bool allowRegion=true, advance=true;
bool readTitle(uintptr_t address,uint8_t* out,size_t n) {
    static const uintptr_t manager=0x122100000;
    if (address==0x149e24d98 && n==8) std::memcpy(out,&manager,n);
    else if (address==manager+0x1c8 && n==4) std::memcpy(out,&chapterId,n);
    else if (address==collab::announcement-16 && n==sizeof window) std::memcpy(out,&window,n);
    else if (address==collab::table && n==sizeof objectives) std::memcpy(out,objectives,n);
    else if ((address==0x1498f84a8 || address==0x149e40e38) && n==1) *out=mission;
    else return false;
    return true;
}
void clues() {
    window.event[0].flags=0x20003;
    for(unsigned i=1;i<6;++i) window.event[i]={collab::ids[i],0x20002};
    for(unsigned i=0;i<6;++i) objectives[5+i]={collab::nodes[i],42,collab::active};
}
void completePhotos() {
    for(unsigned i=0;i<6;++i) objectives[5+i].state=collab::finished;
    objectives[11]={collab::nodes[6],64,collab::active};
}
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
                if (advance && key==hunts::murals.back()) completePhotos();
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
    h.config.register_bool=[](uintptr_t,pengvin_utf8_t key,pengvin_utf8_t,pengvin_utf8_t,bool defaultValue,
        pengvin_config_bool_fn,uintptr_t)->uint32_t{std::string name(reinterpret_cast<const char*>(key.data),key.len);
        if (name=="enabled") active=defaultValue;
        if (name=="prepare_1010") { prepare=defaultValue; return 6; }
        if (name=="jason_hair") { styles[0]=defaultValue; return 3; }
        if (name=="lucia_hair") { styles[1]=defaultValue; return 4; }
        if (name=="lucia_makeup") { styles[2]=defaultValue; return 5; }
        return name=="enabled"?1:2;};
    h.config.get_bool=[](uintptr_t,uint32_t id){return id==6 ? prepare : id>=3 ? styles[id-3] : id==1 && active;};
    h.config.register_button=[](uintptr_t,pengvin_utf8_t,pengvin_utf8_t,pengvin_utf8_t,
        pengvin_config_button_fn fn,uintptr_t id)->uint32_t{
        buttons.push_back({fn,id});
        return 3+id;
    };
    h.config.set_bool=[](uintptr_t,uint32_t id,bool v){if (id==6) prepare=v; else styles[id-3]=v;return true;};
    h.native_watch.watch=[](uintptr_t,const pengvin_native_watch_desc_t* desc)->uint64_t {
        if (desc->hash==0x94072A1041DC457F) { postRead=desc->post;return 9; }
        assert(desc->hash==0x49FBF18A3B499F38 || desc->hash==0x8A50F6947A775EB4);
        observe=desc->pre;
        return ++attached;
    };
    h.native_watch.unwatch=[](uintptr_t,uint64_t id){if(id==9) postRead=nullptr; else --attached;return true;};
    h.saves.watch=[](uintptr_t,const pengvin_save_watcher_t* w,uintptr_t)->uint64_t{watcher=*w;return 1;};
    h.saves.unwatch=[](uintptr_t,uint64_t){return true;};
    h.memory.read=readTitle;
    h.regions.query=[](uintptr_t,uintptr_t address,pengvin_memory_region_t* region) {
        assert(address==collab::announcement-16);
        region->owner=PENGVIN_REGION_OWNER_TITLE;
        region->allocation_base=0x12d400000;
        region->base=0x12d720000;
        region->region_size=0x10000;
        region->state=PENGVIN_MEM_COMMIT;
        region->protect=4;
        return allowRegion;
    };
    h.memory.write=[](uintptr_t address,const uint8_t* data,size_t n){
        assert(address==collab::announcement+4 && n==4);
        ++postWrites;
        std::memcpy(&window.event[0].flags,data,n);
        return true;
    };
    h.natives.invoke=invoke;
    h.natives.on_script_thread=[](){return true;};
    assert(!entry(&h,&cb));
    h.title_timestamp=1794606036;
    static_assert(PENGVIN_MOD_ABI_MINOR==10);
    static_assert(sizeof(pengvin_host_api_t)==1768);
    h.size=offsetof(pengvin_host_api_t,line);
    assert(h.size==1752);
    assert(!entry(&h,&cb) && buttons.empty());
    h.size=sizeof(h)-1;
    assert(!entry(&h,&cb) && buttons.empty());
    h.size=sizeof(h);
    assert(entry(&h,&cb) && buttons.size()==6);
    puts("PASS: 1752-byte ABI 1.9 and truncated 1.10 tables rejected, full 1768-byte ABI 1.10 accepted");

    auto press=[](unsigned i){buttons.at(i).press(buttons.at(i).id,i+3);};
    auto run=[&](unsigned frames=150){
        for(unsigned i=0;i<frames;++i) {
            auto before=writes;
            cb.tick(0,i,0.016,true);
            assert(writes-before<=1);
        }
    };
    assert(active && !prepare && !styles[0] && !styles[1] && !styles[2]);
    for(unsigned i=0;i<2;i++) {
        watcher.on_read(0,PENGVIN_UTF8_LIT("SARC0014"),nullptr);
        uint64_t args[]={collab::ids[0],0};
        postRead(0,0,args,2,nullptr);
        run(4000);
        assert(!writes && !postWrites && !attached && scans.empty());
    }
    puts("PASS: two simulated Chapter 3 loads with default settings and zero gameplay changes");
    objectives[4]={collab::artwork,40,collab::finished};
    objectives[108]={collab::vanessa,40,collab::active};
    objectives[109]={collab::laptop,40,collab::finished};
    objectives[114]={collab::delRio,40,collab::active};
    press(5);run();assert(!writes && last.find("92665")!=std::string::npos);
    objectives[114].state=collab::finished;
    press(5);run();assert(!writes && last.find("already used")!=std::string::npos);
    active=false;press(0);run();active=true;
    mission=true;press(0);run();mission=false;
    unknown=true;press(0);run();unknown=false;
    fail=true;press(0);run();fail=false;
    press(0);cb.tick(0,0,0.016,false);run();
    assert(!writes);
    press(0);run(20);
    assert(writes==6);
    watcher.on_read(0,PENGVIN_UTF8_LIT("SARC0004"),nullptr);
    run();
    assert(writes==6);
    press(0);press(1);run();
    assert(writes==112 && last.find("112/112")!=std::string::npos);
    press(0);run();assert(writes==112);
    press(1);run();assert(writes==115);
    press(2);run();assert(writes==119);
    chapterId=hunts::itemHash("chapter2");
    press(3);run();assert(writes==119 && !postWrites && last.find("Chapter 3")!=std::string::npos);
    chapterId=collab::chapter3;
    allowRegion=false;
    press(3);run();assert(writes==119 && !postWrites);
    allowRegion=true;
    window.event[6]={collab::ids[6],0x120002};
    press(3);run();assert(writes==119 && !postWrites && last.find("closed")!=std::string::npos);
    window.event[6]={};
    window.event[0].flags=0x11;
    press(3);run();assert(writes==119 && !postWrites);
    auto readStory=[](){
        watcher.on_read(0,PENGVIN_UTF8_LIT("SARC0014"),nullptr);
    };
    auto registration=[](){
        uint64_t args[]={collab::ids[0],0};
        postRead(0,0,args,2,nullptr);
    };
    prepare=true;readStory();registration();run();
    assert(!postWrites && !prepare && window.event[0].flags==0x11);
    window.event[0].flags=0;
    active=false;prepare=true;readStory();registration();run();
    assert(!prepare && !postWrites);
    active=true;prepare=true;readStory();
    window.left[1].id^=1;
    registration();run();assert(!prepare && !postWrites);
    window.left[1].id^=1;
    window.event[1]={collab::ids[1],0x20002};
    prepare=true;readStory();registration();run();assert(!prepare && !postWrites);
    window.event[1]={};
    window.event[6]={collab::ids[6],0x120002};
    prepare=true;readStory();registration();run();assert(!prepare && !postWrites);
    window.event[6]={};
    chapterId=hunts::itemHash("chapter2");
    prepare=true;readStory();registration();run();assert(!prepare && !postWrites);
    chapterId=collab::chapter3;
    readStory();registration();run();
    assert(!postWrites);
    prepare=true;readStory();run();registration();
    assert(!prepare && !postWrites);
    prepare=true;readStory();registration();registration();
    assert(postWrites==1 && !prepare && window.event[0].flags==0x20003);
    pengvin_save_blobs_t header{};
    header.title_touches=[](uintptr_t,pengvin_utf8_t){return false;};
    watcher.on_read(0,PENGVIN_UTF8_LIT("SARC0014"),&header);
    clues();
    scans.insert(hunts::murals[2]);
    run(15);mission=true;run(15);mission=false;
    run(90);assert(writes==119);
    run();assert(writes==123 && last.find("objective active")!=std::string::npos);
    press(3);run();assert(writes==123 && postWrites==1);
    objectives[11]={};
    clues();
    press(3);run(320);assert(writes==123 && last.find("Waiting")!=std::string::npos);
    completePhotos();
    press(4);run();assert(writes==138 && last.find("15/15")!=std::string::npos);
    prepare=true;readStory();registration();run();
    assert(!prepare && postWrites==1 && writes==138);
    assert(!attached);
    window.event[6]={collab::ids[6],0x120002};
    prepare=true;readStory();run();
    assert(last.find("closed")!=std::string::npos && !prepare && postWrites==1 && writes==138);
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
    puts("PASS: story loads, post guards, keypad stages, hunt counts, cancellation, resume and repeat actions");
}
