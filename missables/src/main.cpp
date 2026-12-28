#include "performance.h"
#include "version.h"
#include "hunts.h"
#include "collab.h"
#include "styles.h"
#include <atomic>
#include <iterator>

namespace {
const pengvin_host_api_t* api;
uint32_t enabled;
uint64_t watcher;
uint32_t prepareSetting;
uint64_t postWatch;
constexpr uint64_t getPost=0x94072A1041DC457F;
constexpr unsigned muralIndex=3;
static_assert(hunts::list[muralIndex].category==collab::muralGroup);
std::atomic<unsigned> preparing{}, resumeAfterLoad{};
unsigned waitForControl=0, freeSamples=0;
std::atomic<unsigned> request{};
std::atomic<unsigned> generation{};
struct Job {
    const hunts::Hunt* hunt;
    unsigned generation, index, changed;
    bool checked;
    unsigned waiting=0;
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
// Header lookups happen even in free roam. The title reads Save Game Data
// when it is actually switching stories, before any new script can run.
void loaded(uintptr_t,pengvin_utf8_t name,const pengvin_save_blobs_t* blobs) {
    if (!name.data || name.len!=8 || std::memcmp(name.data,"SARC",4)) return;
    for (size_t i=4;i<8;++i) if (name.data[i]<'0' || name.data[i]>'9') return;
    if (blobs && blobs->title_touches &&
        !blobs->title_touches(blobs->ctx,PENGVIN_UTF8_LIT("Save Game Data"))) return;
    preparing=0;
    resumeAfterLoad=0;
    request=0;
    const auto epoch=++generation;
    if (prepareSetting && api->config.set_bool && api->config.get_bool(api->config.ctx,prepareSetting))
        preparing=epoch;
}
// The game builds the clue list immediately after it reads the announcement during load.
// Consume exactly one request. A second load, disabled mod, or missing registration cancels it.
bool consume(unsigned epoch) {
    return epoch && epoch==generation.load() && watcher &&
        api->config.get_bool(api->config.ctx,prepareSetting) &&
        api->config.set_bool(api->config.ctx,prepareSetting,false) &&
        api->config.get_bool(api->config.ctx,enabled) && epoch==generation.load();
}
void postRead(uintptr_t,uint64_t,const uint64_t* args,uint32_t argc,const uint64_t*) {
    if (!args || argc!=2 || uint32_t(args[0])!=collab::ids[0]) return;
    const auto epoch=preparing.exchange(0);
    if (!consume(epoch)) return;
    auto stage=collab::evaluate(*api);
    if (stage==collab::Stage::unopened) {
        if (epoch!=generation.load() || !collab::open(*api)) {
            perf.note("1010 announcement could not be verified. Photos skipped.");
            return;
        }
        perf.note("1010 announcement opened. Waiting for title objectives.");
    } else if (stage!=collab::Stage::photos) {
        perf.note("1010 preparation skipped. Story unchanged.");
        return;
    }
    waitForControl=freeSamples=0;
    resumeAfterLoad=epoch;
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
const char* garageReady="Southside Storage objective active. Walk to the keypad and enter 1010.";
bool checkCollab(bool verify) {
    const auto stage=collab::evaluate(*api);
    switch (stage) {
        case collab::Stage::early:
            stop("1010 begins in Chapter 3. No photos added.");
            break;
        case collab::Stage::closed:
            stop("The 1010 collab has closed. Existing progress preserved.");
            break;
        case collab::Stage::garage:
            stop(garageReady);
            break;
        case collab::Stage::unopened:
            stop("Turn on 1010 next load, then reload this story to skip the hunt.");
            break;
        case collab::Stage::photos:
            if (!verify) return true;
            [[fallthrough]];
        case collab::Stage::waiting:
            if (verify && job.waiting<300) return false;
            stop("Waiting for the 1010 story objective. Check your phone before retrying.");
            break;
        default:
            stop("Could not verify 1010 story data. Check your save and game version.");
    }
    return false;
}
void checkDelRio() {
    collab::Garages g{};
    if (!collab::garages(*api,g))
        return stop("Could not read the Del Rio Boulevard objectives.");
    if (g.keypad==collab::finished)
        return stop("Del Rio Boulevard keypad already used. Progress preserved.");
    if (g.puzzle==collab::finished && g.invitation==collab::active && g.keypad==collab::active)
        return stop("Del Rio Boulevard keypad objective active. Enter 92665 at the garage.");
    stop("Del Rio Boulevard keypad inactive. Check Vanessa’s laptop in Chapter 3.");
}
void step() {
    const auto& hunt = *job.hunt;
    const bool murals=hunt.category==collab::muralGroup;
    if (murals && job.checked && job.index==hunt.count) {
        if (job.waiting++==0 && call(hunts::progress,hunt.category)!=hunt.count)
            return stop("Photo count pending. Check the collection in free roam.");
        if (job.waiting==1 || job.waiting%10==0) checkCollab(true);
        return;
    }
    if (!job.checked) {
        perf.activity |= Perf::Scan;
        if (job.index==0 && hunt.category==0xeda00091) {
            auto id=collab::chapter(*api);
            if (id!=collab::chapter3 && id!=collab::chapter4 && id!=collab::chapter5)
                return stop("Use No Flusher from Chapter 3 onward. No tags added.");
        }
        if (job.index==0 && call(hunts::total,hunt.category)!=hunt.count)
            return stop("Collection size changed. No scans added.");
        for (unsigned i=0; i<8 && job.index<hunt.count; ++i) {
            if (call(hunts::category,hunt.items[job.index++])!=hunt.category)
                return stop("Unknown collection item. No scans added.");
        }
        if (job.index==hunt.count) {
            if (murals && !checkCollab(false)) return;
            job.checked=true;
            job.index=0;
        }
        return;
    }
    if (job.index<hunt.count) {
        perf.activity |= Perf::Observe;
        if (murals && !checkCollab(false)) return;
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
    if (hunt.category==0x9179d7b0) {
        collab::Garages g{};
        if (collab::garages(*api,g) && g.art==collab::finished)
            return stop("AHOL 112/112 · Artwork objective complete. Check for the Diablo Roofing text.");
        if (++job.waiting<45) return;
        return stop("AHOL 112/112 · Diablo Roofing follow-up unconfirmed. Check your phone.");
    }
    if (hunt.category==0xeda00091)
        return stop("No Flusher 15/15 · Check the group chat and wait for the HQ invitation.");
    char message[170];
    std::snprintf(message,sizeof message,"%s · %u/%u found · %u added",hunt.label,count,hunt.count,job.changed);
    stop(message);
}
void tick(uintptr_t,uint32_t frame,double dt,bool ready) {
    if (styles::groups[0].setting && api->native_watch.watch && api->native_watch.unwatch &&
        api->config.set_bool && api->natives.on_script_thread())
        styles::update(*api,ready && api->config.get_bool(api->config.ctx,enabled));
    const auto epoch=generation.load();
    if (!ready) freeSamples=0;
    if (ready && (preparing.load() || resumeAfterLoad.load()) && api->natives.on_script_thread()) {
        if (preparing.load() && consume(preparing.exchange(0))) {
            auto stage=collab::evaluate(*api);
            if (stage==collab::Stage::photos) {
                waitForControl=freeSamples=0;
                resumeAfterLoad=epoch;
            } else if (stage==collab::Stage::closed)
                report("1010 already closed. Existing progress preserved.");
            else if (stage==collab::Stage::garage) report(garageReady);
            else if (stage==collab::Stage::early) report("1010 begins in Chapter 3. No changes.");
            else report("1010 registration unavailable on this load. No changes.");
        }
        if (auto pending=resumeAfterLoad.load()) {
            if (pending!=epoch || request.load() || !api->config.get_bool(api->config.ctx,enabled))
                resumeAfterLoad=0;
            else if (++waitForControl>3600) {
                resumeAfterLoad=0;
                report("1010 paused. Use Southside Storage in free roam.");
            } else if (waitForControl%15==0) {
                // The initial fade can briefly report free roam before control settles.
                freeSamples=freeRoam() ? freeSamples+1 : 0;
                if (freeSamples>=8 && generation.load()==epoch) {
                    resumeAfterLoad=0;
                    selectHunt(muralIndex,0);
                }
            }
        }
    }
    auto choice=request.load();
    if (!choice) { job={}; return; }
    if (!ready || !api->natives.on_script_thread() || !watcher ||
        !api->config.get_bool(api->config.ctx,enabled) ||
        (job.hunt && job.generation!=epoch)) return stop("Cancelled. Resume in story free roam.");
    perf.begin();
    if (!freeRoam()) stop("Return to free roam and select the hunt again.");
    else if (choice==std::size(hunts::list)+1) checkDelRio();
    else if (choice>std::size(hunts::list)) stop("Unknown action.");
    else {
        if (!job.hunt) job={&hunts::list[choice-1],epoch,0,0,false};
        step();
    }
    perf.end(frame,dt);
}
void shutdown(uintptr_t user) {
    if (watcher) api->saves.unwatch(api->saves.ctx,watcher);
    if (postWatch) api->native_watch.unwatch(api->native_watch.ctx,postWatch);
    postWatch=0;
    prepareSetting=0;
    preparing=resumeAfterLoad=0;
    styles::detach(api->native_watch);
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
    if (!cfg.register_button(cfg.ctx,view("del_rio"),view("Check Vanessa’s keypad"),
        view("Check the laptop and Del Rio Boulevard objectives without changing the story."),
        selectHunt,std::size(hunts::list))) return false;
    // The launcher enumerates controls without providing runtime watch APIs.
    prepareSetting=cfg.register_bool(cfg.ctx,view("prepare_1010"),view("1010 next load"),
        view("Once only. Reload a Chapter 3 story to open the collab and skip its photos. Leaves the keypad to you."),false,nullptr,0);
    if (!prepareSetting) return false;
    for (auto& group:styles::groups) {
        group.setting=cfg.register_bool(cfg.ctx,view(group.key),view(group.label),
            view("Experimental. Allow magazine styles in script availability checks while enabled. Reopen the shop."),false,nullptr,0);
        if (!group.setting) return false;
    }
    if (!perf.install(h)) return false;
    if (h->saves.watch && h->saves.unwatch) {
        const pengvin_save_watcher_t watch{sizeof(watch),nullptr,loaded,nullptr,nullptr};
        watcher=h->saves.watch(h->saves.ctx,&watch,0);
    }
    if (watcher && cfg.set_bool && h->native_watch.watch && h->native_watch.unwatch &&
        h->memory.write && h->regions.query) {
        const pengvin_native_watch_desc_t desc{sizeof desc,getPost,nullptr,postRead,0};
        postWatch=h->native_watch.watch(h->native_watch.ctx,&desc);
    }
    cb->tick=tick;
    cb->shutdown=shutdown;
    perf.note(watcher ? MOD_LABEL " ready" : MOD_LABEL " inactive, save watcher unavailable");
    return true;
}
