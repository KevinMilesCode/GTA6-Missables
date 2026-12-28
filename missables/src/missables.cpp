#include "pengvin_mod.h"
#include <atomic>

namespace {
const pengvin_host_api_t* host = nullptr;
std::atomic<bool> pending{false};
constexpr uint64_t unlockStation = 0xEE3CB3E2D33ED8E3ULL;
constexpr uint64_t vault = 0x914C61B6;
void requestVault(uintptr_t, pengvin_config_id_t) noexcept {
    pending.store(true);
}
void tick(uintptr_t, uint32_t, double, bool ready) noexcept {
    if (!pending.load() || !host->natives.on_script_thread() || !pending.exchange(false)) return;
    if (!ready || !host->natives.exists(unlockStation)) {
        host->log(host->ctx, PENGVIN_LOG_INFO, PENGVIN_UTF8_LIT("Vault request discarded. Player or native unavailable."));
        return;
    }
    uint64_t result{};
    const bool sent = host->natives.invoke(unlockStation, &vault, 1, &result, 1);
    host->log(host->ctx, PENGVIN_LOG_INFO, sent
        ? PENGVIN_UTF8_LIT("Vault request sent. Check the radio menu. Persistence unverified.")
        : PENGVIN_UTF8_LIT("Vault request failed."));
}
}
extern "C" __attribute__((visibility("default")))
bool pengvin_mod_entry(const pengvin_host_api_t* h, pengvin_mod_callbacks_t* cb) noexcept {
    if (!h || !cb || h->abi_version != PENGVIN_MOD_ABI_VERSION || h->size < sizeof(*h)
        || cb->size < sizeof(*cb) || h->title_timestamp != 1794606036
        || !h->config.register_button || !h->log || !h->natives.exists
        || !h->natives.invoke || !h->natives.on_script_thread) return false;
    host = h;
    pending.store(false);
    if (!h->config.register_button(h->config.ctx, PENGVIN_UTF8_LIT("vault"),
        PENGVIN_UTF8_LIT("Unlock The Vault"),
        PENGVIN_UTF8_LIT("Experimental. Use in story free roam. May persist in your save."),
        requestVault, 0)) return false;
    cb->tick = tick;
    return true;
}
