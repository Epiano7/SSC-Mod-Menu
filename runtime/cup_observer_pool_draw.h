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
    if(!native_hud::fingerprint(base+0x58c039,139,0x28794c1a9408da19ULL)||
       !native_hud::fingerprint(base+0x58cf79,104,0xe54ea651e438423aULL)||
       !native_hud::fingerprint(base+0x58bf0e,19,0xa3403ef223598b00ULL)) return false;
    ssc_cup_pool_fill_resume=base+0x58c047;
    ssc_cup_pool_text_resume=base+0x58cf87;
    ssc_cup_pool_slot_resume=base+0x58bf1e;
    ssc_cup_map_world_ptr=base+0xdf65d0;
    const PerspectiveSite sites[]={
        {base+0x58c040,reinterpret_cast<uintptr_t>(ssc_cup_pool_fill),7},
        {base+0x58cf80,reinterpret_cast<uintptr_t>(ssc_cup_pool_text),7},
        {base+0x58bf19,reinterpret_cast<uintptr_t>(ssc_cup_pool_slot),5}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_map_dot(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x42caa4,300,0x2f4a9e207b304a9fULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf65d0;
    ssc_cup_map_dot_resume=base+0x42caaa;
    if(!native_hud::fingerprint(base+0x42d1f5,76,0xf0b507187d45f8e8ULL)) return false;
    ssc_cup_ally_rgb=base+0xfc3748;
    ssc_cup_enemy_rgb=base+0xfc3664;
    ssc_cup_map_team_resume=base+0x42d209;
    ssc_cup_map_team_draw=base+0x42d22f;
    const PerspectiveSite sites[]={
        {base+0x42caa4,reinterpret_cast<uintptr_t>(ssc_cup_map_dot),6},
        {base+0x42d200,reinterpret_cast<uintptr_t>(ssc_cup_map_team_color),9}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_tint(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3bd125,42,0x287159cc91e46599ULL)||
       !native_hud::fingerprint(base+0x3bd17b,42,0xb95fccf30a5a84e4ULL)||
       !native_hud::fingerprint(base+0x3bd23a,24,0x1f78f91d9a023619ULL)||
       !native_hud::fingerprint(base+0x3b8f4c,511,0x2997b7040e48ef49ULL)) return false;
    if(!native_hud::fingerprint(base+0x3bd161,20,0xced97bd645f2d713ULL)) return false;
    ssc_cup_tint_setting_address=base+0xfbda72;
    ssc_cup_tint_setting_resume=base+0x3bd168;
    ssc_cup_tint_setting_allowed=base+0x3bd16e;
    ssc_cup_tint_normal=base+0x3bd12f;
    ssc_cup_tint_allowed=base+0x3bd142;
    ssc_cup_tint_alpha_resume=base+0x3bd183;
    ssc_cup_tint_width_resume=base+0x3bd242;
    const PerspectiveSite sites[]={
        {base+0x3bd125,reinterpret_cast<uintptr_t>(ssc_cup_tint_gate),10},
        {base+0x3bd161,reinterpret_cast<uintptr_t>(ssc_cup_tint_setting),7},
        {base+0x3bd17b,reinterpret_cast<uintptr_t>(ssc_cup_tint_alpha),8},
        {base+0x3bd23a,reinterpret_cast<uintptr_t>(ssc_cup_tint_width),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool vitals_smoothing_supported=false,world_hp_color_supported=false,skill_color_supported=false;
inline bool spectator_labels_supported=false;

inline bool attach_spectator_labels(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3e2d5a,51,0xbd3402db0504cda5ULL)||
       !native_hud::fingerprint(base+0x42255b,54,0xa5a262acebfa67a3ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf65d0;
    ssc_cup_late_draft_resume=base+0x3e2d60;
    ssc_cup_late_draft_empty=base+0x3e2d62;
    ssc_cup_banner_resume=base+0x42256d;
    ssc_cup_banner_skip=base+0x422923;
    const PerspectiveSite sites[]={
        {base+0x3e2d5a,reinterpret_cast<uintptr_t>(ssc_cup_late_draft_cards),6},
        {base+0x422565,reinterpret_cast<uintptr_t>(ssc_cup_spectating_banner),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_skill_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3027e2,48,0x255a7caabd5dabd6ULL)||
       !native_hud::fingerprint(base+0x30389e,57,0x787f4aaf73951a12ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf65d0;
    ssc_cup_radiate_color_resume=base+0x302804;
    ssc_cup_poison_color_resume=base+0x3038c7;
    ssc_cup_radiate_friendly_red=base+0xc8568c;
    ssc_cup_poison_friendly_color=base+0xc87cc0;
    ssc_cup_poison_enemy_color=base+0xc87c10;
    const PerspectiveSite sites[]={
        {base+0x3027fd,reinterpret_cast<uintptr_t>(ssc_cup_radiate_color),7},
        {base+0x3038c0,reinterpret_cast<uintptr_t>(ssc_cup_poison_trail_color),7}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_world_hp_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x859ba1,24,0x121e3d6f80fea3ccULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf65d0;
    ssc_cup_world_hp_resume=base+0x859ba9;
    ssc_cup_world_hp_draw=base+0x859c38;
    const PerspectiveSite sites[]={{base+0x859ba1,reinterpret_cast<uintptr_t>(ssc_cup_world_hp_color),8}};
    return attach_projection_sites(base,sites);
}

inline bool attach_vitals_smoothing(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3ef95b,9,0x87f45e3c3c82e8d1ULL)||
       !native_hud::fingerprint(base+0x3ef318,8,0xe5d28c582253ececULL)||
       !native_hud::fingerprint(base+0x3ef32a,8,0xe5d28c582253ececULL)) return false;
    ssc_cup_smooth_health_resume=base+0x3ef964;
    ssc_cup_smooth_shield_gate_resume=base+0x3ef320;
    ssc_cup_smooth_shield_fill_resume=base+0x3ef332;
    const PerspectiveSite sites[]={
        {base+0x3ef95b,reinterpret_cast<uintptr_t>(ssc_cup_smooth_health),9},
        {base+0x3ef318,reinterpret_cast<uintptr_t>(ssc_cup_smooth_shield_gate),8},
        {base+0x3ef32a,reinterpret_cast<uintptr_t>(ssc_cup_smooth_shield_fill),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_chem_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x591654,116,0xbb0a69b04c331f18ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf65d0;
    ssc_cup_chem_stock=base+0x591659;
    ssc_cup_chem_friendly=base+0x591694;
    const PerspectiveSite sites[]={{base+0x591654,reinterpret_cast<uintptr_t>(ssc_cup_chem_color),5}};
    return attach_projection_sites(base,sites);
}
}
