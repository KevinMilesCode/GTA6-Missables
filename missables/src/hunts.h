#pragma once
#include <array>
#include <cstdint>

namespace hunts {
constexpr uint32_t itemHash(const char* text) {
    uint32_t value = 0;
    while (*text) {
        value += static_cast<unsigned char>(*text++);
        value += value << 10;
        value ^= value >> 6;
    }
    value += value << 3;
    value ^= value >> 11;
    return value + (value << 15);
}

constexpr auto streetArt() {
    std::array<uint32_t,112> keys{};
    char name[] = "streetartaholtrashloc000";
    for (unsigned i = 1; i <= keys.size(); ++i) {
        name[sizeof(name)-4] = '0' + i/100;
        name[sizeof(name)-3] = '0' + i/10%10;
        name[sizeof(name)-2] = '0' + i%10;
        keys[i-1] = itemHash(name);
    }
    return keys;
}
constexpr auto art = streetArt();
static_assert(art[0] == 0xfde58ff0);
constexpr std::array<uint32_t,3> vault{0x03b2ce68,0x9d1f8143,0x0e91e426};
constexpr std::array<uint32_t,4> sniper{0x6b7782d1,0xe04d6c7b,0x6b0a8203,0x7d35264c};

// 099–103, in photo order. Each belongs to the same five-item group on 1.0.2.1.
constexpr std::array<uint32_t,5> murals{0x59818da8,0x9c16f4d0,0x8ac4522b,0xc18ebfbf,0xae5f1960};

constexpr std::array<uint32_t,15> tags{
    0x3d4045ec,0x1071ed60,0xfa40c0fe,0x2bf5a46b,0x1da807d0,
    0x47795b72,0x793b3ef5,0x628d1199,0x745fb53a,0x5de48844,
    0x8fb46be3,0x9091e11e,0xc67c4cf2,0xb447a889,0xec4e9896
};

struct Hunt {
    const char* key;
    const char* label;
    const char* description;
    uint32_t category;
    const uint32_t* items;
    unsigned count;
};
constexpr Hunt list[] = {
    {"ahol", "Finish AHOL scans", "Count missing artwork toward all 112. Check your phone for Diablo Roofing. The game may pay its reward.", 0x9179d7b0, art.data(), art.size()},
    {"vault", "The Vault Radio", "Count the three venue posters and let the game unlock the station.", 0xa79c78fa, vault.data(), vault.size()},
    {"sniper", "The Sniper of La Perle", "Count the four posters for this playlist.", 0x595a1e75, sniper.data(), sniper.size()},
    {"murals", "1010 mural photos", "Experimental. Use during the 1010 collab. Check for the text before going to Southside Storage. Keypad code 1010.", 0xc8922beb, murals.data(), murals.size()},
    {"no_flusher", "No Flusher · Thrax clues", "Finish the 15 tag scans. Investigate the garage clues and steal the Thrax yourself.", 0xeda00091, tags.data(), tags.size()}
};
constexpr uint64_t category = 0xE5A161098DA2AD0D;
constexpr uint64_t total = 0x9D152BCB9D354824;
constexpr uint64_t found = 0xB2C37E9607C2C225;
constexpr uint64_t progress = 0x2FF01EA5AB9E37DE;
constexpr uint64_t record = 0x0C793668C159D1A9;
constexpr uint64_t visible = 0x0430B50DC8065BD9;
constexpr uint64_t switching = 0xAD6886E212DF34E0;
constexpr uint64_t cutscene = 0x5729033625EDA6F2;
}
