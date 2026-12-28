#pragma once
#include "hunts.h"
#include "pengvin_mod.h"

namespace collab {
constexpr uint32_t chapter3=hunts::itemHash("chapter3");
constexpr uint32_t chapter4=hunts::itemHash("chapter4");
constexpr uint32_t chapter5=hunts::itemHash("chapter5");
static_assert(chapter3==0xc1d950a4);
inline uint32_t chapter(const pengvin_host_api_t& h) {
    uintptr_t manager=0;
    uint32_t id=0;
    if (!h.memory.read(h.title_base+0x09e24d98,reinterpret_cast<uint8_t*>(&manager),sizeof manager)
        || manager<0x10000 || manager>UINTPTR_MAX-0x1cc || (manager&7)
        || !h.memory.read(manager+0x1c8,reinterpret_cast<uint8_t*>(&id),sizeof id)) return 0;
    return id;
}

// Observed in the active post table of this PengVIn/title build, never the save buffer.
// Check the title reservation, surrounding post IDs and every populated event slot.
// The game's post-delivery query reports 2,176 entries with an eight-byte stride.
constexpr uintptr_t postTable=0x12d720450;
constexpr uintptr_t announcement=postTable+89*8;
constexpr uint32_t ids[]={0x5f5eeb7e,0x162fd921,0xe44a767b,0x60116e03,0x3cfda7dc,0x87cfbd83,0x7ee3eb93};
struct Post { uint32_t id, flags; };
struct Window { Post left[2], event[7], right[2]; };
static_assert(sizeof(Window)==88);
inline bool read(const pengvin_host_api_t& h, Window& w) {
    constexpr auto base=announcement-2*sizeof(Post);
    pengvin_memory_region_t region{};
    region.size=sizeof region;
    if (!h.regions.query || !h.regions.query(h.regions.ctx,base,&region) ||
        region.owner!=PENGVIN_REGION_OWNER_TITLE || region.allocation_base!=0x12d400000 ||
        region.state!=PENGVIN_MEM_COMMIT || region.protect!=4 || region.base>base ||
        region.region_size<sizeof w || base-region.base>region.region_size-sizeof w ||
        !h.memory.read(base,reinterpret_cast<uint8_t*>(&w),sizeof w)) return false;
    if (w.left[0].id!=0x2cb5862c || w.left[1].id!=0xf3c01442 ||
        w.right[0].id!=0xfe801bf5 || w.right[1].id!=0xc321696e ||
        w.event[0].id!=ids[0]) return false;
    for (unsigned i=1;i<7;++i) {
        auto p=w.event[i];
        if (p.id!=ids[i] && (p.id || p.flags)) return false;
    }
    return true;
}

constexpr uint32_t muralGroup=0xc8922beb;
constexpr uint32_t nodes[]={0xb85c52a4,0x7606c959,0xa840adcc,0xda61120c,0x0a37f1b9,0xbeee5b27,0x67ea0c41};
constexpr uint32_t active=0x20000, finished=0x30041;
struct Objective { uint32_t id, time, state; };
struct Progress {
    unsigned photos=0;
    uint32_t garage=0;
    bool allPhotos=false;
};
// The first 512 objective rows of the supported build. Only read exact matches.
// All progression changes come from game scripts.
constexpr uintptr_t table=0x12d724c50;
constexpr uint32_t artwork=0xbc36d416, laptop=0x078b0066, vanessa=0x3a53e4f1, delRio=0x4af76bca;
struct Garages {
    uint32_t art=0, puzzle=0, invitation=0, keypad=0;
};
inline bool garages(const pengvin_host_api_t& h, Garages& g) {
    Objective entries[512]{};
    if (!h.memory.read(table,reinterpret_cast<uint8_t*>(entries),sizeof entries)) return false;
    for (const auto& row:entries) {
        auto* dst=row.id==artwork ? &g.art : row.id==laptop ? &g.puzzle :
                  row.id==vanessa ? &g.invitation : row.id==delRio ? &g.keypad : nullptr;
        if (!dst) continue;
        if (*dst || !row.state) return false;
        *dst=row.state;
    }
    return true;
}
inline bool progress(const pengvin_host_api_t& h,Progress& p) {
    Objective entries[512]{};
    if (!h.memory.read(table,reinterpret_cast<uint8_t*>(entries),sizeof entries)) return false;
    unsigned seen=0,done=0;
    for (const auto& row:entries) {
        if (!row.id) continue;
        for (unsigned i=0;i<7;++i) {
            if (row.id!=nodes[i]) continue;
            if (seen&(1u<<i)) return false;
            seen|=1u<<i;
            if (i==6) p.garage=row.state;
            else if (row.state==finished) done|=1u<<i;
            else if (row.state!=active) return false;
        }
    }
    p.photos=seen&0x3f;
    p.allPhotos=done==0x3f;
    return true;
}

enum class Stage { unknown, early, unopened, waiting, photos, garage, closed };
inline Stage evaluate(const pengvin_host_api_t& h) {
    const auto id=chapter(h);
    if (id==hunts::itemHash("chapter1") || id==hunts::itemHash("chapter2")) return Stage::early;
    Window w{};
    if ((id!=chapter3 && id!=chapter4 && id!=chapter5) || !read(h,w)) return Stage::unknown;
    if (w.event[6].id) return Stage::closed;
    Progress p{};
    if (!progress(h,p)) return Stage::unknown;
    if (p.garage==finished) return Stage::closed;
    if (p.garage && p.garage!=active) return Stage::unknown;
    unsigned clues=0;
    for (unsigned i=1;i<=5;++i) clues+=w.event[i].id!=0;
    if (p.garage==active && p.allPhotos && clues==5) return Stage::garage;
    if (p.photos==0x3f && !p.garage && clues==5 && (w.event[0].flags&0x10001)) return Stage::photos;
    if (!p.photos && !p.garage && !clues &&
        (w.event[0].flags==0 || w.event[0].flags==0x20002)) return Stage::unopened;
    return Stage::waiting;
}

// Only ever add the feed delivery and Lucia read bits to a pristine announcement.
// Never touch clues, a previously read post, the closing post, or quest outcomes.
inline bool open(const pengvin_host_api_t& h) {
    if (!h.memory.write || evaluate(h)!=Stage::unopened) return false;
    constexpr uint32_t deliveredRead=0x20003;
    Window check{};
    return h.memory.write(announcement+sizeof(uint32_t),
                          reinterpret_cast<const uint8_t*>(&deliveredRead),sizeof deliveredRead)
        && read(h,check) && check.event[0].flags==deliveredRead;
}
}
