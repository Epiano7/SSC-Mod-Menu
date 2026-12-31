#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>

namespace ssc_cup_observer {
inline constexpr uintptr_t actor_stride = 0x34e0;

inline std::optional<uintptr_t> followed_actor(uintptr_t first, uintptr_t last,
                                                int local, int followed) {
    if (!first || last < first || (last - first) % actor_stride) return {};
    const auto count = (last - first) / actor_stride;
    if (count > 2048 || local < 0 || uintptr_t(local) >= count ||
        followed < 0 || uintptr_t(followed) >= count || followed == local) return {};
    return first + uintptr_t(followed) * actor_stride;
}

struct SpectatorVitals {
    float health_fill;
    float shield_fill;
};

// The game's replicated actor state reconstructs HP/shield from native
// percentages. Keep the fills in the same units as the native bars.
template<class Read>
std::optional<SpectatorVitals> read_spectator_vitals(uintptr_t actor, int slot, Read read) {
    int stored_slot=-1, kind=-1, mode=-1;
    unsigned char dead=1, active=0;
    float maximum=0.f, health=0.f, shield=0.f;
    if (!actor||!read(actor+0x78,stored_slot)||stored_slot!=slot||
        !read(actor+0x7dc,kind)||kind<0||kind>1||!read(actor,dead)||dead||
        !read(actor+0x81,active)||active!=1||!read(actor+0x8a0,mode)||mode==3||
        !read(actor+0x858,maximum)||!read(actor+0x13a4,health)||!read(actor+0x13a8,shield)) return {};
    if (!std::isfinite(maximum)||maximum<1.f||maximum>1000000.f||
        !std::isfinite(health)||health<=0.f||health>1000000.f||
        !std::isfinite(shield)||shield<0.f||shield>1000000.f) return {};
    return SpectatorVitals{std::min(health/maximum,1.f),std::min(shield/maximum,3.f)};
}

inline std::optional<uintptr_t> public_alias_entry(uintptr_t first, uintptr_t last,
                                                   int slot, int seed) {
    constexpr uintptr_t stride = 32;
    if (!first || last <= first || (last - first) % stride || slot < 0 || slot >= 2048) return {};
    const auto count = (last - first) / stride;
    const int64_t index = int64_t(slot) + seed;
    if (count > 4096 || index < 0 || index > INT32_MAX) return {};
    return first + uintptr_t(index) % count * stride;
}

inline float stock_low_hp_fade(float previous,float hp,float maximum,int mode,double frame_seconds) {
    if(!std::isfinite(previous)||!std::isfinite(hp)||!std::isfinite(maximum)||
       maximum<=0.f||!std::isfinite(frame_seconds)||frame_seconds<=0.) return 0.f;
    hp=std::max(hp,0.f);
    const bool below=hp<.6f*maximum;
    const float target=below&&mode!=5?
        1.f-std::clamp((hp-.15f*maximum)/std::max(1.f,.45f*maximum),0.f,1.f):0.f;
    const float step=float(frame_seconds*(target>previous?30.:(below?2.:4.)));
    return target>previous?std::min(previous+step,target):std::max(previous-step,target);
}

// Ease the drawn fill toward the replicated value. Game counters still read
// the current sample. Cap a stalled frame's step to avoid a visible snap.
inline float smooth_spectator_fill(float previous,float target,double seconds) {
    if(!std::isfinite(previous)||!std::isfinite(target)) return target;
    if(!std::isfinite(seconds)||seconds<=0.) return previous;
    if(std::abs(target-previous)<.001f) return target;
    const auto weight=float(-std::expm1(-std::min(seconds,.05)/.055));
    return previous+(target-previous)*weight;
}

inline std::optional<int> displayed_pool_xp(float value) {
    if (!std::isfinite(value) || value < 0.f || value > 100000000.f) return {};
    return static_cast<int>(value);
}
}
