#pragma once

namespace ssc_cup_observer {
using WantedDraw=void(__cdecl*)(uintptr_t,float,float*);
using StatusDraw=void(__cdecl*)(uintptr_t,unsigned char,unsigned char);

struct alignas(16) CombatDrawObject {
    std::array<unsigned char,0x3200> context{};
    std::array<unsigned char,actor_stride> actor{};
};
inline CombatDrawObject combat_ammo,combat_wanted,combat_hearts;
alignas(16) inline std::array<std::array<unsigned char,combat_hud::weapon_size>,combat_hud::slot_limit> ammo_records{};
inline std::array<combat_hud::Weapon,combat_hud::slot_limit> ammo_slots{};
inline uintptr_t ammo_catalog=0;
inline size_t ammo_count=0;
inline bool hearts_draw_supported=false;
extern "C" {
inline uintptr_t ssc_cup_hearts_context=0,ssc_cup_hearts_resume=0,ssc_cup_hearts_cleanup=0;
void ssc_cup_hearts_tail();
}

template<class Buffer,class T> void hud_field(Buffer& buffer,size_t offset,const T& value) {
    std::memcpy(buffer.data()+offset,&value,sizeof value);
}
inline void set_draw_actor(CombatDrawObject& draw) {
    hud_field(draw.context,0,reinterpret_cast<uintptr_t>(draw.actor.data()));
}
inline uintptr_t set_combat_context(CombatDrawObject& draw,uintptr_t context) {
    set_draw_actor(draw);
    std::array<float,5> style{};
    std::array<float,2> position{};
    if(!ssc_names::read(context+0x2ab0,style)||!ssc_names::read(context+0x30d4,position)) return 0;
    hud_field(draw.context,0x2ab0,style);
    hud_field(draw.context,0x30d4,position);
    return reinterpret_cast<uintptr_t>(draw.context.data());
}

inline bool build_ammo_draw(const combat_hud::Weapons& state) {
    uintptr_t table=0,first=0,last=0;
    using ssc_names::read;
    if(!read(sampled_base+0xfba138,table)||!table||!read(table,first)||!read(table+8,last)||!first||
       last<=first||(last-first)%combat_hud::weapon_size||(last-first)/combat_hud::weapon_size>512) return false;
    if(first!=ammo_catalog||ammo_count!=state.count||ammo_slots!=state.slots) {
        ammo_catalog=0;
        for(size_t i=0;i<state.count;++i) {
            const auto& w=state.slots[i];
            uintptr_t match=0;
            for(auto record=first;record<last;record+=combat_hud::weapon_size) {
                int id=-1,slot=-1;
                if(!read(record+0x20c,id)||id!=w.id||
                   !read(record+0x4b0,slot)||slot!=w.slot) continue;
                match=record;
                break;
            }
            if(!match||!ssc_names::read_bytes(match,ammo_records[i].data(),combat_hud::weapon_size)) return false;
            auto& record=ammo_records[i];
            hud_field(record,0x278,w.loaded);
            hud_field(record,0x280,0.f);
            hud_field(record,0x284,w.clips);
            hud_field(record,0x298,w.reserve);
            hud_field(record,0x4f0,w.capacity);
            hud_field(record,0x28c,w.stage);
            int limit=0;
            std::memcpy(&limit,record.data()+0x4f4,sizeof limit);
            hud_field(record,0x4f4,std::max(limit,w.clips));
        }
        ammo_catalog=first;
        ammo_count=state.count;
        ammo_slots=state.slots;
    }
    auto& actor=combat_ammo.actor;
    const auto begin=reinterpret_cast<uintptr_t>(ammo_records.data());
    const auto end=begin+state.count*combat_hud::weapon_size;
    hud_field(actor,0x12a0,begin);
    hud_field(actor,0x12a8,end);
    hud_field(actor,0x12b0,end);
    hud_field(actor,0x28fc,static_cast<int>(state.active));
    return true;
}

inline void draw_vanilla_ammo(uintptr_t context,const NativeView& view) {
    if(!ammo_layout||!has_stats(view)||!visible.contains("weapons")) return;
    const auto state=wire_weapons(visible["weapons"]);
    if(!state||!build_ammo_draw(*state)) return;
    const auto object=set_combat_context(combat_ammo,context);
    if(object) reinterpret_cast<native_hud::Draw>(sampled_base+0x41e5d0)(object);
}

inline void draw_vanilla_wanted(uintptr_t context,float alpha,float* inset) {
    auto original=reinterpret_cast<WantedDraw>(sampled_base+0x41db90);
    const auto view=native_view();
    if(!view) {
        reinterpret_cast<WantedDraw>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))+0x41db90)(context,alpha,inset);
        return;
    }
    if(!has_stats(*view)||!visible.contains("wanted")) return;
    const auto w=wire_wanted(visible["wanted"]);
    if(!w) return;
    const auto object=set_combat_context(combat_wanted,context);
    if(!object) return;
    auto& actor=combat_wanted.actor;
    hud_field(actor,0x7fc,w->stars);
    hud_field(actor,0x800,w->threshold);
    hud_field(actor,0x814,w->timer);
    hud_field(actor,0x818,w->pulse);
    original(object,alpha,inset);
}

inline void draw_vanilla_status(uintptr_t context,unsigned char match_type,unsigned char extra) {
    const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    auto original=reinterpret_cast<StatusDraw>(base+0x421470);
    const auto view=native_view();
    const auto h=hearts_draw_supported&&spectator_labels_supported&&match_type==0&&extra==0&&
        view&&has_stats(*view)&&visible.contains("hearts")?wire_hearts(visible["hearts"]):std::nullopt;
    int maximum=0,unit=0;
    if(!h||!ssc_names::read(base+0xfbdcd0,maximum)||maximum<=0||
       !ssc_names::read(base+0xfbdca0,unit)||unit<=0) {
        original(context,match_type,extra);
        return;
    }
    // Both labels occupy the same position. The followed player's counter takes
    // the banner's place while it is active. Keep any other stock notices.
    const auto hide=ssc_cup_hide_banner;
    ssc_cup_hide_banner=1;
    original(context,match_type,extra);
    ssc_cup_hide_banner=hide;
    set_draw_actor(combat_hearts);
    hud_field(combat_hearts.actor,0x8a4,h->state);
    hud_field(combat_hearts.actor,0xd34,h->progress);
    original(reinterpret_cast<uintptr_t>(combat_hearts.context.data()),0,0);
}

inline bool attach_hearts_draw(uintptr_t base) {
    if(!hearts_layout||!native_hud::fingerprint(base+0x422b84,7,0xa742d468e0596c5fULL)||
       !native_hud::fingerprint(base+0x427dae,55,0x5f0dc1dc7abd9272ULL)) return false;
    ssc_cup_hearts_context=reinterpret_cast<uintptr_t>(combat_hearts.context.data());
    ssc_cup_hearts_resume=base+0x422b8b;
    ssc_cup_hearts_cleanup=base+0x427dae;
    const PerspectiveSite sites[]={{base+0x422b84,reinterpret_cast<uintptr_t>(ssc_cup_hearts_tail),7}};
    return attach_projection_sites(base,sites);
}
}
