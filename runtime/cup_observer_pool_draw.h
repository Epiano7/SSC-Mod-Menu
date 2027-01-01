#pragma once

namespace ssc_cup_observer {
struct PoolView {
    uintptr_t world=0,viewer=0,actor=0,first=0,last=0;
    int slot=-1,has_pools=0;
};
static_assert(offsetof(PoolView,slot)==40 && offsetof(PoolView,has_pools)==44 && offsetof(PoolView,first)==24 && offsetof(PoolView,last)==32);
extern "C" {
inline PoolView ssc_cup_pool_view;
inline uintptr_t ssc_cup_visible_team[2048]{};
inline uintptr_t ssc_cup_ally_rgb=0,ssc_cup_enemy_rgb=0;
inline uintptr_t ssc_cup_map_team_resume=0,ssc_cup_map_team_draw=0;
void ssc_cup_map_team_color();
inline uintptr_t ssc_cup_world_hp_resume=0,ssc_cup_world_hp_draw=0;
void ssc_cup_world_hp_color();
void ssc_cup_radiate_color();
void ssc_cup_poison_trail_color();
void ssc_cup_late_draft_cards();
void ssc_cup_spectating_banner();
inline uintptr_t ssc_cup_hud_viewer=0,ssc_cup_hud_world=0;
[[gnu::used]] inline unsigned char ssc_cup_hide_banner=0;
inline uintptr_t ssc_cup_late_draft_resume=0,ssc_cup_late_draft_empty=0;
inline uintptr_t ssc_cup_banner_resume=0,ssc_cup_banner_skip=0;
inline uintptr_t ssc_cup_radiate_color_resume=0,ssc_cup_poison_color_resume=0;
inline uintptr_t ssc_cup_radiate_friendly_red=0,ssc_cup_poison_friendly_color=0,ssc_cup_poison_enemy_color=0;
inline uintptr_t ssc_cup_pool_fill_resume=0,ssc_cup_pool_text_resume=0;
inline uintptr_t ssc_cup_map_dot_resume=0,ssc_cup_map_world_ptr=0,ssc_cup_pool_slot_resume=0;
void ssc_cup_pool_fill();
void ssc_cup_pool_text();
void ssc_cup_pool_slot();
void ssc_cup_map_dot();
inline uintptr_t ssc_cup_tint_owner=0,ssc_cup_tint_normal=0,ssc_cup_tint_allowed=0;
inline uintptr_t ssc_cup_tint_alpha_resume=0,ssc_cup_tint_width_resume=0;
inline int ssc_cup_tint_slot=-1;
inline float ssc_cup_tint_value=0;
[[gnu::used]] inline unsigned char ssc_cup_tint_drawing=0;
void ssc_cup_tint_gate();
void ssc_cup_tint_setting();
inline uintptr_t ssc_cup_tint_setting_address=0,ssc_cup_tint_setting_resume=0,ssc_cup_tint_setting_allowed=0;
void ssc_cup_smooth_health();
void ssc_cup_smooth_shield_gate();
void ssc_cup_smooth_shield_fill();
inline uintptr_t ssc_cup_smooth_context=0,ssc_cup_smooth_health_resume=0;
inline uintptr_t ssc_cup_smooth_shield_gate_resume=0,ssc_cup_smooth_shield_fill_resume=0;
inline float ssc_cup_smooth_hp_fill=0,ssc_cup_smooth_shield=0;
void ssc_cup_tint_alpha();
void ssc_cup_tint_width();
inline uintptr_t ssc_cup_chem_stock=0,ssc_cup_chem_friendly=0;
void ssc_cup_chem_color();
}
inline bool pool_draw_supported=false,map_dot_supported=false,tint_supported=false,chem_color_supported=false;

struct PerspectiveSite {
    uintptr_t address, target;
    size_t length;
};

template<size_t Count>
bool attach_projection_sites(uintptr_t base,const PerspectiveSite (&sites)[Count]){
    for(const auto& site:sites)if(site.length<5||site.length>16)return false;
    unsigned char* bridge=nullptr;
    for(uintptr_t offset=0x10000;offset<0x60000000&&!bridge;offset+=0x10000)
        bridge=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>((base+offset)&~uintptr_t(0xffff)),
                                                         4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!bridge) return false;
    for(size_t i=0;i<Count;++i){
        const unsigned char code[]={0xff,0x25,0,0,0,0};
        std::memcpy(bridge+16*i,code,sizeof code);
        std::memcpy(bridge+16*i+6,&sites[i].target,sizeof sites[i].target);
    }
    DWORD previous[Count]{},ignored=0;
    if(!VirtualProtect(bridge,4096,PAGE_EXECUTE_READ,&ignored)){
        VirtualFree(bridge,0,MEM_RELEASE);
        return false;
    }
    size_t ready=0;
    for(const auto& site:sites){
        if(!VirtualProtect(reinterpret_cast<void*>(site.address),site.length,PAGE_EXECUTE_READWRITE,&previous[ready]))break;
        ++ready;
    }
    if(ready!=Count){
        while(ready){
            const auto i=--ready;
            VirtualProtect(reinterpret_cast<void*>(sites[i].address),sites[i].length,previous[i],&ignored);
        }
        VirtualFree(bridge,0,MEM_RELEASE);
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(),bridge,16*Count);
    for(size_t i=0;i<Count;++i){
        unsigned char jump[16];
        std::fill(std::begin(jump),std::end(jump),0x90);
        jump[0]=0xe9;
        const int32_t offset=static_cast<int32_t>(reinterpret_cast<uintptr_t>(bridge+16*i)-(sites[i].address+5));
        std::memcpy(jump+1,&offset,sizeof offset);
        std::memcpy(reinterpret_cast<void*>(sites[i].address),jump,sites[i].length);
        FlushInstructionCache(GetCurrentProcess(),reinterpret_cast<void*>(sites[i].address),sites[i].length);
    }
    for(size_t i=Count;i-->0;)
        VirtualProtect(reinterpret_cast<void*>(sites[i].address),sites[i].length,previous[i],&ignored);
    return true;
}

inline bool attach_pool_draw(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x58d6c9,139,0x57fc9afaee85c4c7ULL)||
       !native_hud::fingerprint(base+0x58e609,104,0x1ae8d506bc52d8d3ULL)||
       !native_hud::fingerprint(base+0x58d59e,19,0xa3403ef223598b00ULL)) return false;
    ssc_cup_pool_fill_resume=base+0x58d6d7;
    ssc_cup_pool_text_resume=base+0x58e617;
    ssc_cup_pool_slot_resume=base+0x58d5ae;
    ssc_cup_map_world_ptr=base+0xdf95d0;
    const PerspectiveSite sites[]={
        {base+0x58d6d0,reinterpret_cast<uintptr_t>(ssc_cup_pool_fill),7},
        {base+0x58e610,reinterpret_cast<uintptr_t>(ssc_cup_pool_text),7},
        {base+0x58d5a9,reinterpret_cast<uintptr_t>(ssc_cup_pool_slot),5}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_map_dot(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x42e164,300,0xce75345e0cb81eacULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf95d0;
    ssc_cup_map_dot_resume=base+0x42e16a;
    if(!native_hud::fingerprint(base+0x42e8b5,76,0x083ba24ec4e7453aULL)) return false;
    ssc_cup_ally_rgb=base+0xfc67b0;
    ssc_cup_enemy_rgb=base+0xfc66cc;
    ssc_cup_map_team_resume=base+0x42e8c9;
    ssc_cup_map_team_draw=base+0x42e8ef;
    const PerspectiveSite sites[]={
        {base+0x42e164,reinterpret_cast<uintptr_t>(ssc_cup_map_dot),6},
        {base+0x42e8c0,reinterpret_cast<uintptr_t>(ssc_cup_map_team_color),9}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_tint(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3be7a5,42,0x0d27655daa7899b7ULL)||
       !native_hud::fingerprint(base+0x3be7fb,42,0xaa138b96bfc75b12ULL)||
       !native_hud::fingerprint(base+0x3be8ba,24,0x860b22d6e3730516ULL)||
       !native_hud::fingerprint(base+0x3ba5cc,511,0x1279d74172bd4f95ULL)) return false;
    if(!native_hud::fingerprint(base+0x3be7e1,20,0xd74e0154aedbf24eULL)) return false;
    ssc_cup_tint_setting_address=base+0xfc0ad2;
    ssc_cup_tint_setting_resume=base+0x3be7e8;
    ssc_cup_tint_setting_allowed=base+0x3be7ee;
    ssc_cup_tint_normal=base+0x3be7af;
    ssc_cup_tint_allowed=base+0x3be7c2;
    ssc_cup_tint_alpha_resume=base+0x3be803;
    ssc_cup_tint_width_resume=base+0x3be8c2;
    const PerspectiveSite sites[]={
        {base+0x3be7a5,reinterpret_cast<uintptr_t>(ssc_cup_tint_gate),10},
        {base+0x3be7e1,reinterpret_cast<uintptr_t>(ssc_cup_tint_setting),7},
        {base+0x3be7fb,reinterpret_cast<uintptr_t>(ssc_cup_tint_alpha),8},
        {base+0x3be8ba,reinterpret_cast<uintptr_t>(ssc_cup_tint_width),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool vitals_smoothing_supported=false,world_hp_color_supported=false,skill_color_supported=false;
inline bool spectator_labels_supported=false;

inline bool attach_spectator_labels(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3e441a,51,0xbd3402db0504cda5ULL)||
       !native_hud::fingerprint(base+0x423c1b,54,0xc8014f7e041bf2f8ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf95d0;
    ssc_cup_late_draft_resume=base+0x3e4420;
    ssc_cup_late_draft_empty=base+0x3e4422;
    ssc_cup_banner_resume=base+0x423c2d;
    ssc_cup_banner_skip=base+0x423fe3;
    const PerspectiveSite sites[]={
        {base+0x3e441a,reinterpret_cast<uintptr_t>(ssc_cup_late_draft_cards),6},
        {base+0x423c25,reinterpret_cast<uintptr_t>(ssc_cup_spectating_banner),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_skill_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3039d2,48,0x13c781d55cb7e8f6ULL)||
       !native_hud::fingerprint(base+0x304a8e,57,0x574eadbd2fb17f98ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf95d0;
    ssc_cup_radiate_color_resume=base+0x3039f4;
    ssc_cup_poison_color_resume=base+0x304ab7;
    ssc_cup_radiate_friendly_red=base+0xc87fec;
    ssc_cup_poison_friendly_color=base+0xc8a680;
    ssc_cup_poison_enemy_color=base+0xc8a5d0;
    const PerspectiveSite sites[]={
        {base+0x3039ed,reinterpret_cast<uintptr_t>(ssc_cup_radiate_color),7},
        {base+0x304ab0,reinterpret_cast<uintptr_t>(ssc_cup_poison_trail_color),7}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_world_hp_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x858ff1,24,0x121e3d6f80fea3ccULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf95d0;
    ssc_cup_world_hp_resume=base+0x858ff9;
    ssc_cup_world_hp_draw=base+0x859088;
    const PerspectiveSite sites[]={{base+0x858ff1,reinterpret_cast<uintptr_t>(ssc_cup_world_hp_color),8}};
    return attach_projection_sites(base,sites);
}

inline bool attach_vitals_smoothing(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3f101b,9,0x87f45e3c3c82e8d1ULL)||
       !native_hud::fingerprint(base+0x3f09d8,8,0xe5d28c582253ececULL)||
       !native_hud::fingerprint(base+0x3f09ea,8,0xe5d28c582253ececULL)) return false;
    ssc_cup_smooth_health_resume=base+0x3f1024;
    ssc_cup_smooth_shield_gate_resume=base+0x3f09e0;
    ssc_cup_smooth_shield_fill_resume=base+0x3f09f2;
    const PerspectiveSite sites[]={
        {base+0x3f101b,reinterpret_cast<uintptr_t>(ssc_cup_smooth_health),9},
        {base+0x3f09d8,reinterpret_cast<uintptr_t>(ssc_cup_smooth_shield_gate),8},
        {base+0x3f09ea,reinterpret_cast<uintptr_t>(ssc_cup_smooth_shield_fill),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_chem_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x592ce4,116,0x77c3dd24a2c0095fULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf95d0;
    ssc_cup_chem_stock=base+0x592ce9;
    ssc_cup_chem_friendly=base+0x592d24;
    const PerspectiveSite sites[]={{base+0x592ce4,reinterpret_cast<uintptr_t>(ssc_cup_chem_color),5}};
    return attach_projection_sites(base,sites);
}
}
