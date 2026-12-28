#include "performance.h"
#include "version.h"
#include "hunts.h"
#include "styles.h"
#include <atomic>
#include <iterator>

namespace {
const pengvin_host_api_t* api;
uint32_t enabled;
uint64_t watcher;
std::atomic<unsigned> request{};
std::atomic<unsigned> generation{};
struct Job {
    const hunts::Hunt* hunt;
    unsigned generation, index, changed;
    bool checked;
} job{};

pengvin_utf8_t view(const char* text) {
    return {reinterpret_cast<const uint8_t*>(text),std::strlen(text)};
}
void report(const char* text) {
    perf.note(text);
    if (api->toast) api->toast(api->ctx,view(text),5000);
}
void stop(const char* message) {
    job = {};
    request.store(0);
    report(message);
}
void selectHunt(uintptr_t index, pengvin_config_id_t) {
    if (!api->config.get_bool(api->config.ctx,enabled)) return;
    unsigned idle = 0;
    request.compare_exchange_strong(idle,index+1);
}
void load(uintptr_t,pengvin_utf8_t name) {
    if (name.len >= 4 && name.data && !std::memcmp(name.data,"SARC",4)) {
        ++generation;
        request.store(0);
    }
}
void loaded(uintptr_t user,pengvin_utf8_t name,const pengvin_save_blobs_t*) {
    load(user,name);
}
uint32_t call(uint64_t id, uint32_t key=0, uint32_t value=0) {
    uint64_t args[]{key,value}, result{};
    ++perf.calls;
    size_t count = id==hunts::found || id==hunts::category ? 1 :
                   id==hunts::record || id==hunts::total || id==hunts::progress ? 2 : 0;
    if (!api->natives.invoke(id,args,count,&result,1)) return UINT32_MAX;
    return static_cast<uint32_t>(result);
}
bool freeRoam() {
    uint8_t mission=1,activity=1;
    return api->memory.read(api->title_base+0x098F84A8,&mission,1) && !mission &&
           api->memory.read(api->title_base+0x09E40E38,&activity,1) && !activity &&
           call(hunts::visible)==1 && call(hunts::switching)==0 && call(hunts::cutscene)==0;
}
void step() {
    const auto& hunt = *job.hunt;
    if (!job.checked) {
        perf.activity |= Perf::Scan;
        if (job.index==0 && call(hunts::total,hunt.category)!=hunt.count)
            return stop("Collection size changed. No scans added.");
        for (unsigned i=0; i<8 && job.index<hunt.count; ++i) {
            if (call(hunts::category,hunt.items[job.index++])!=hunt.category)
                return stop("Unknown collection item. No scans added.");
        }
        if (job.index==hunt.count) {
            job.checked=true;
            job.index=0;
        }
        return;
    }
    if (job.index<hunt.count) {
        perf.activity |= Perf::Observe;
        auto item=hunt.items[job.index++];
        auto previous=call(hunts::found,item);
        if (previous==1) return;
        if (previous!=0 || job.generation!=generation.load())
            return stop("Scan interrupted. Check progress before retrying.");
        perf.activity |= Perf::Act;
        if (call(hunts::record,item,1)==UINT32_MAX || call(hunts::found,item)!=1)
            return stop("Scan unconfirmed. Retry in free roam to resume.");
        ++job.changed;
        return;
    }
    auto count=call(hunts::progress,hunt.category);
    if (count!=hunt.count) return stop("Game count pending. Check the collection in free roam.");
    char message[170];
    std::snprintf(message,sizeof message,"%s · %u/%u found · %u added",hunt.label,count,hunt.count,job.changed);
    stop(message);
}
void tick(uintptr_t,uint32_t frame,double dt,bool ready) {
    if (styles::groups[0].setting && api->natives.on_script_thread())
        styles::update(*api,ready && api->config.get_bool(api->config.ctx,enabled));
    const auto epoch=generation.load();
    auto choice=request.load();
    if (!choice) { job={}; return; }
    if (!ready || !api->natives.on_script_thread() || !watcher ||
        !api->config.get_bool(api->config.ctx,enabled) ||
        (job.hunt && job.generation!=epoch)) return stop("Cancelled. Resume in story free roam.");
    perf.begin();
    if (!freeRoam()) stop("Return to free roam and select the hunt again.");
    else {
        if (!job.hunt) job={&hunts::list[choice-1],epoch,0,0,false};
        step();
    }
    perf.end(frame,dt);
}
void shutdown(uintptr_t user) {
    styles::detach(api->native_watch);
    if (watcher) api->saves.unwatch(api->saves.ctx,watcher);
    watcher=0;
    request.store(0);
    job={};
    stopPerf(user);
}
}
extern "C" __attribute__((visibility("default")))
bool pengvin_mod_entry(const pengvin_host_api_t* h,pengvin_mod_callbacks_t* cb) {
    if (!h || !cb || h->abi_version!=PENGVIN_MOD_ABI_VERSION || h->size<sizeof(*h) ||
        cb->size<sizeof(*cb) || h->title_timestamp!=1794606036 || h->title_image_size<=0x09E40E38 ||
        !h->title_base || !h->memory.read || !h->natives.invoke || !h->natives.on_script_thread ||
        !h->log || !h->config.register_bool || !h->config.register_button || !h->config.get_bool) return false;
    api=h;
    const auto& cfg=h->config;
    enabled=cfg.register_bool(cfg.ctx,view("enabled"),view("Enabled"),
        view("One-shot actions can persist in your story save. Disable to cancel pending scans."),true,nullptr,0);
    if (!enabled) return false;
    for (unsigned i=0;i<std::size(hunts::list);++i) {
        const auto& hunt=hunts::list[i];
        if (!cfg.register_button(cfg.ctx,view(hunt.key),view(hunt.label),view(hunt.description),selectHunt,i))
            return false;
    }
    if (h->native_watch.watch && h->native_watch.unwatch && cfg.set_bool) {
        for (auto& group:styles::groups) {
            group.setting=cfg.register_bool(cfg.ctx,view(group.key),view(group.label),
                view("Experimental. Allow magazine styles in script availability checks while enabled. Reopen the shop."),false,nullptr,0);
            if (!group.setting) return false;
        }
    }
    if (!perf.install(h)) return false;
    if (h->saves.watch && h->saves.unwatch) {
        const pengvin_save_watcher_t watch{sizeof(watch),load,loaded,nullptr,nullptr};
        watcher=h->saves.watch(h->saves.ctx,&watch,0);
    }
    cb->tick=tick;
    cb->shutdown=shutdown;
    perf.note(watcher ? MOD_LABEL " ready" : MOD_LABEL " inactive, save watcher unavailable");
    return true;
}
