#pragma once
namespace ssc_cup_observer {
inline bool (*mask_local_hud)(int)=nullptr;
inline bool native_vitals_supported=false;
inline bool native_team_supported=false;
inline bool native_presentation_supported=false;
inline uintptr_t (*team_view_actor)(uintptr_t)=nullptr;
inline void (*draw_native_vitals)(uintptr_t)=nullptr;
inline bool native_wanted_hook=false,native_hearts_hook=false;
inline void (*draw_native_wanted)(uintptr_t,float,float*)=nullptr;
inline void (*draw_native_status)(uintptr_t,unsigned char,unsigned char)=nullptr;
inline int (*name_color)(uintptr_t,float&,float&,float&)=nullptr;
}
