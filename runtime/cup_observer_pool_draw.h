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
    if(!native_hud::fingerprint(base+0x58c149,139,0x80313ebd54623cf2ULL)||
       !native_hud::fingerprint(base+0x58d089,104,0x766d48de5441e401ULL)||
       !native_hud::fingerprint(base+0x58c01e,19,0xa3403ef223598b00ULL)) return false;
    ssc_cup_pool_fill_resume=base+0x58c157;
    ssc_cup_pool_text_resume=base+0x58d097;
    ssc_cup_pool_slot_resume=base+0x58c02e;
    ssc_cup_map_world_ptr=base+0xdf35d0;
    const PerspectiveSite sites[]={
        {base+0x58c150,reinterpret_cast<uintptr_t>(ssc_cup_pool_fill),7},
        {base+0x58d090,reinterpret_cast<uintptr_t>(ssc_cup_pool_text),7},
        {base+0x58c029,reinterpret_cast<uintptr_t>(ssc_cup_pool_slot),5}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_map_dot(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x42ccf4,300,0xbbbb220b7b13aca6ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf35d0;
    ssc_cup_map_dot_resume=base+0x42ccfa;
    if(!native_hud::fingerprint(base+0x42d445,76,0xf935f880e164a447ULL)) return false;
    ssc_cup_ally_rgb=base+0xfc0738;
    ssc_cup_enemy_rgb=base+0xfc0654;
    ssc_cup_map_team_resume=base+0x42d459;
    ssc_cup_map_team_draw=base+0x42d47f;
    const PerspectiveSite sites[]={
        {base+0x42ccf4,reinterpret_cast<uintptr_t>(ssc_cup_map_dot),6},
        {base+0x42d450,reinterpret_cast<uintptr_t>(ssc_cup_map_team_color),9}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_tint(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3bd475,42,0x32653a184f297683ULL)||
       !native_hud::fingerprint(base+0x3bd4cb,42,0x833a8777cc047cd8ULL)||
       !native_hud::fingerprint(base+0x3bd58a,24,0x6e6ff3b6538b5e5bULL)||
       !native_hud::fingerprint(base+0x3b92c5,511,0x9658525c1e5ef420ULL)) return false;
    if(!native_hud::fingerprint(base+0x3bd4b1,20,0xfa554df133cb4351ULL)) return false;
    ssc_cup_tint_setting_address=base+0xfbaa72;
    ssc_cup_tint_setting_resume=base+0x3bd4b8;
    ssc_cup_tint_setting_allowed=base+0x3bd4be;
    ssc_cup_tint_normal=base+0x3bd47f;
    ssc_cup_tint_allowed=base+0x3bd492;
    ssc_cup_tint_alpha_resume=base+0x3bd4d3;
    ssc_cup_tint_width_resume=base+0x3bd592;
    const PerspectiveSite sites[]={
        {base+0x3bd475,reinterpret_cast<uintptr_t>(ssc_cup_tint_gate),10},
        {base+0x3bd4b1,reinterpret_cast<uintptr_t>(ssc_cup_tint_setting),7},
        {base+0x3bd4cb,reinterpret_cast<uintptr_t>(ssc_cup_tint_alpha),8},
        {base+0x3bd58a,reinterpret_cast<uintptr_t>(ssc_cup_tint_width),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool vitals_smoothing_supported=false,world_hp_color_supported=false,skill_color_supported=false;
inline bool spectator_labels_supported=false;

inline bool attach_spectator_labels(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3e302a,51,0xbd3402db0504cda5ULL)||
       !native_hud::fingerprint(base+0x4227ab,54,0x841c06315d3dcc3cULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf35d0;
    ssc_cup_late_draft_resume=base+0x3e3030;
    ssc_cup_late_draft_empty=base+0x3e3032;
    ssc_cup_banner_resume=base+0x4227bd;
    ssc_cup_banner_skip=base+0x422b73;
    const PerspectiveSite sites[]={
        {base+0x3e302a,reinterpret_cast<uintptr_t>(ssc_cup_late_draft_cards),6},
        {base+0x4227b5,reinterpret_cast<uintptr_t>(ssc_cup_spectating_banner),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_skill_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x302bf2,48,0x1715af42c709bb11ULL)||
       !native_hud::fingerprint(base+0x303cae,57,0xdbb560e2ac942f44ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf35d0;
    ssc_cup_radiate_color_resume=base+0x302c14;
    ssc_cup_poison_color_resume=base+0x303cd7;
    ssc_cup_radiate_friendly_red=base+0xc8335c;
    ssc_cup_poison_friendly_color=base+0xc859d0;
    ssc_cup_poison_enemy_color=base+0xc85920;
    const PerspectiveSite sites[]={
        {base+0x302c0d,reinterpret_cast<uintptr_t>(ssc_cup_radiate_color),7},
        {base+0x303cd0,reinterpret_cast<uintptr_t>(ssc_cup_poison_trail_color),7}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_world_hp_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x858cff,24,0xc0b81545194e2331ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf35d0;
    ssc_cup_world_hp_resume=base+0x858d07;
    ssc_cup_world_hp_draw=base+0x858d96;
    const PerspectiveSite sites[]={{base+0x858cff,reinterpret_cast<uintptr_t>(ssc_cup_world_hp_color),8}};
    return attach_projection_sites(base,sites);
}

inline bool attach_vitals_smoothing(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x3efc1b,9,0x87f45e3c3c82e8d1ULL)||
       !native_hud::fingerprint(base+0x3ef5d8,8,0xe5d28c582253ececULL)||
       !native_hud::fingerprint(base+0x3ef5ea,8,0xe5d28c582253ececULL)) return false;
    ssc_cup_smooth_health_resume=base+0x3efc24;
    ssc_cup_smooth_shield_gate_resume=base+0x3ef5e0;
    ssc_cup_smooth_shield_fill_resume=base+0x3ef5f2;
    const PerspectiveSite sites[]={
        {base+0x3efc1b,reinterpret_cast<uintptr_t>(ssc_cup_smooth_health),9},
        {base+0x3ef5d8,reinterpret_cast<uintptr_t>(ssc_cup_smooth_shield_gate),8},
        {base+0x3ef5ea,reinterpret_cast<uintptr_t>(ssc_cup_smooth_shield_fill),8}
    };
    return attach_projection_sites(base,sites);
}

inline bool attach_chem_color(uintptr_t base) {
    if(!native_hud::fingerprint(base+0x591764,116,0xc7bd4ef33b61b639ULL)) return false;
    ssc_cup_map_world_ptr=base+0xdf35d0;
    ssc_cup_chem_stock=base+0x591769;
    ssc_cup_chem_friendly=base+0x5917a4;
    const PerspectiveSite sites[]={{base+0x591764,reinterpret_cast<uintptr_t>(ssc_cup_chem_color),5}};
    return attach_projection_sites(base,sites);
}
}
