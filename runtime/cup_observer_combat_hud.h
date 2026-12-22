#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace ssc_cup_observer::combat_hud {
constexpr size_t weapon_size=0x758;
constexpr size_t slot_limit=4;
struct Weapon {
    int id=0, slot=0, loaded=0, capacity=0, clips=0, reserve=0, stage=0;
    bool operator==(const Weapon& b) const {
        return id==b.id&&slot==b.slot&&loaded==b.loaded&&capacity==b.capacity&&
               clips==b.clips&&reserve==b.reserve&&stage==b.stage;
    }
};
struct Weapons {
    std::array<Weapon,slot_limit> slots{};
    size_t count=0, active=0;
};
struct Wanted { float stars, threshold, timer, pulse; };
struct Hearts { int progress, state; };

inline bool valid(const Weapon& w) {
    return w.id>=0&&w.id<=1023&&w.slot>=0&&w.slot<4&&w.loaded>=0&&w.loaded<=10000&&
           w.capacity>=1&&w.capacity<=10000&&w.clips>=0&&w.clips<=100&&
           w.reserve>=0&&w.reserve<=100000&&w.stage>=0&&w.stage<=100;
}
inline bool valid(const Wanted& w) {
    return w.stars>=1.f&&w.stars<=10.f&&w.threshold>0.f&&w.threshold<=100000.f&&
           w.timer>=0.f&&w.timer<=3600.f&&w.pulse>=0.f&&w.pulse<=10.f;
}
template<class Read> bool player_hud_visible(uintptr_t actor,Read read) {
    unsigned char hidden=0,transition=0,active=0;
    return actor&&read(actor+0x864,hidden)&&!hidden&&read(actor+0x865,transition)&&!transition&&
           read(actor+0x81,active)&&active==1;
}
template<class Read> std::optional<Wanted> read_wanted(uintptr_t actor,Read read) {
    Wanted w{};
    if(!player_hud_visible(actor,read)||!read(actor+0x7fc,w.stars)||!read(actor+0x800,w.threshold)||
       !read(actor+0x814,w.timer)||!read(actor+0x818,w.pulse)||!valid(w)) return {};
    return w;
}
template<class Read> std::optional<Hearts> read_hearts(uintptr_t actor,Read read) {
    Hearts h{};
    if(!player_hud_visible(actor,read)||!read(actor+0x8a4,h.state)||h.state<1||h.state>16||
       !read(actor+0xd34,h.progress)||h.progress<0||h.progress>100000) return {};
    return h;
}
template<class Read> std::optional<Weapons> read_weapons(uintptr_t actor,Read read) {
    Weapons result;
    uintptr_t first=0,last=0;
    int active=-1;
    if(!player_hud_visible(actor,read)||!read(actor+0x28fc,active)||active<0||
       !read(actor+0x12a0,first)||!read(actor+0x12a8,last)||!first||last<=first||
       (last-first)%weapon_size||(last-first)/weapon_size>slot_limit) return {};
    result.count=(last-first)/weapon_size;
    result.active=std::min(size_t(active),result.count-1);
    std::array<bool,slot_limit> found{};
    for(size_t i=0;i<result.count;++i) {
        const auto p=first+i*weapon_size;
        auto& w=result.slots[i];
        int max_clips=0;
        if(!read(p+0x21c,w.id)||!read(p+0x4c0,w.slot)||!read(p+0x288,w.loaded)||
           !read(p+0x500,w.capacity)||!read(p+0x294,w.clips)||!read(p+0x504,max_clips)||
           !read(p+0x2a8,w.reserve)||!read(p+0x29c,w.stage)||max_clips<0) return {};
        w.clips=std::clamp(w.clips,0,max_clips);
        if(!valid(w)||found[w.slot]) return {};
        found[w.slot]=true;
    }
    uintptr_t check_first=0,check_last=0;
    int check_active=-1;
    if(!read(actor+0x12a0,check_first)||check_first!=first||!read(actor+0x12a8,check_last)||
       check_last!=last||!read(actor+0x28fc,check_active)||active!=check_active) return {};
    return result;
}
}
