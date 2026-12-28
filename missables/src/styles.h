#pragma once
#include "pengvin_mod.h"
#include <atomic>
#include <iterator>

namespace styles {
// The magazine shop item IDs are separate from the scan IDs. See CREDITS.md.
constexpr uint32_t jason[] = {0x684bd597,0x5ff9f58b,0x8b49eecc,0x30d31103,0x6a8a0aab,0x55ea8b7b,0x317da28b};
constexpr uint32_t lucia[] = {0x69d7cbbd,0x27cb6724,0x254bc70b,0xcdb118a2,0xacbf2958,0x61adddbe,0xbd5de29f};
constexpr uint32_t makeup[] = {0xa0e11195,0x6b2b262a,0x6b9e2714,0x7da64b20,0xd7286217,0x034eba97,0xc45dd88e,0x23a9fb35};
struct Group {
    const char* key;
    const char* label;
    const uint32_t* items;
    unsigned count;
    uint32_t setting;
};
Group groups[] = {
    {"jason_hair","Jason · magazine hair",jason,std::size(jason),0},
    {"lucia_hair","Lucia · magazine hair",lucia,std::size(lucia),0},
    {"lucia_makeup","Lucia · magazine makeup",makeup,std::size(makeup),0}
};
constexpr uint64_t lookups[] = {0x49FBF18A3B499F38,0x8A50F6947A775EB4};
uint64_t handles[2]{};
std::atomic<unsigned> mask{};
bool allow(uintptr_t,uint64_t,const uint64_t* args,uint32_t argc,uint64_t* result) {
    const auto active=mask.load(std::memory_order_relaxed);
    if (!active || !args || !result || argc!=2) return false;
    const uint32_t key=args[0];
    for (unsigned i=0;i<std::size(groups);++i) {
        if (!(active & (1u<<i))) continue;
        const auto& group=groups[i];
        for (unsigned j=0;j<group.count;++j) {
            if (group.items[j]==key) {
                result[0]=1;
                return true;
            }
        }
    }
    return false;
}
void detach(const pengvin_native_watch_api_t& watch) {
    mask=0;
    for (auto& handle:handles) {
        if (handle) watch.unwatch(watch.ctx,handle);
        handle=0;
    }
}
void update(const pengvin_host_api_t& h,bool active) {
    unsigned desired=0;
    if (active) {
        for (unsigned i=0;i<std::size(groups);++i)
            if (h.config.get_bool(h.config.ctx,groups[i].setting)) desired|=1u<<i;
    }
    if (desired==mask.load()) return;
    const auto& watch=h.native_watch;
    if (!desired) return detach(watch);
    if (!handles[0]) {
        for (unsigned i=0;i<std::size(handles);++i) {
            pengvin_native_watch_desc_t desc{sizeof(desc),lookups[i],allow,nullptr,0};
            handles[i]=watch.watch(watch.ctx,&desc);
            if (!handles[i]) {
                detach(watch);
                for (auto& group:groups) h.config.set_bool(h.config.ctx,group.setting,false);
                h.log(h.ctx,PENGVIN_LOG_WARN,PENGVIN_UTF8_LIT("Style checks unavailable. Style switches reset."));
                return;
            }
        }
    }
    mask=desired;
}
}
