#pragma once

namespace ssc_cup_observer {
namespace native_hud {
constexpr uint32_t entry_rva=0x3ef350;
constexpr uint32_t cut_rva=0x3f0838;
constexpr uint32_t cleanup_rva=0x3f1b37;
constexpr uint32_t hud_call_rva=0x3bd679;
constexpr uint32_t hud_target_rva=0x3f7550;
constexpr uint32_t ally_rva=0x814000;
constexpr uint32_t team_call_rva=0x3be6bc;
constexpr uint32_t team_roster_rva=0x23e700;
constexpr uint32_t team_skills_rva=0x3bef87;
using Draw=void(__cdecl*)(uintptr_t);
using Ally=unsigned char(__cdecl*)(uintptr_t,uintptr_t,unsigned char);
inline Draw render=nullptr;
inline Ally allies=nullptr;
inline bool names_supported=false;

// Read-only player pointer, with private storage for the renderer's smoothing.
struct Context {
    uintptr_t actor=0;
    std::byte before_trails[0x210-sizeof(uintptr_t)]{};
    std::array<float,4> trails{};
    std::byte before_fade[0x2ab0-0x220]{};
    float fade_factor=1.f;
    float opacity=1.f;
    std::array<float,3> tint{};
    std::byte before_position[0x30d4-0x2ac4]{};
    std::array<float,2> position{};
};
static_assert(offsetof(Context,trails)==0x210 && offsetof(Context,fade_factor)==0x2ab0 &&
              offsetof(Context,opacity)==0x2ab4 &&
              offsetof(Context,tint)==0x2ab8 && offsetof(Context,position)==0x30d4);
inline Context scratch;
inline int last_slot=-1;

inline bool fingerprint(uintptr_t address,size_t size,uint64_t expected) {
    unsigned char data[cut_rva-entry_rva+6];
    if(size>sizeof data||!ssc_names::read_bytes(address,data,size)) return false;
    uint64_t hash=14695981039346656037ULL;
    for(size_t i=0;i<size;++i) hash=(hash^data[i])*1099511628211ULL;
    return hash==expected;
}

// Stop the private invocation after HP/shield and their text. The native
// viewport and temporary text objects are restored by the game's own tail.
inline bool attach(uintptr_t base) {
    if(!base) return false;
    names_supported=fingerprint(base+ally_rva,837,0x652d1c1d9a9bad8dULL)&&
                    fingerprint(base+0x850d78,155,0xe82a63abfcda98a7ULL);
    native_presentation_supported=fingerprint(base+0x851cda,5,0x2aa4ad43894a51a3ULL)&&
        fingerprint(base+0x851ea3,5,0x833008fc8b28d929ULL)&&
        fingerprint(base+0x3bd664,5,0x08dd47181c69feb9ULL);
    if(names_supported) allies=reinterpret_cast<Ally>(base+ally_rva);
    native_team_supported=fingerprint(base+team_roster_rva,0x37d,0x86b3eca87a751598ULL)&&
        fingerprint(base+0x3be683,63,0xc6d6ab4995b4e8abULL)&&
        fingerprint(base+0x3bee22,362,0x5d1136431b998285ULL);
    if(!fingerprint(base+entry_rva,cut_rva-entry_rva+6,0x60ef29954fb7ddb0ULL)||
       !fingerprint(base+cleanup_rva,142,0x12b8b0275e0b9201ULL)||
       !fingerprint(base+hud_call_rva,5,0x9de83137d7b9c550ULL)) return false;

    unsigned char* gate=nullptr;
    for(uintptr_t offset=0x10000;offset<0x60000000&&!gate;offset+=0x10000)
        gate=static_cast<unsigned char*>(VirtualAlloc(reinterpret_cast<void*>((base+offset)&~uintptr_t(0xffff)),
                                                       4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!gate) return false;
    // cmp r14,[scratch], followed by either native cleanup or the original
    // mov rbx,[r14]; test rbx,rbx and resume. Only the private context skips.
    unsigned char code[]={
        0x9c, 0x4c,0x3b,0x35,0x17,0,0,0, 0x75,0x07, 0x9d,
        0xff,0x25,0x16,0,0,0, 0x9d, 0x49,0x8b,0x1e,0x48,0x85,0xdb,
        0xff,0x25,0x11,0,0,0, 0x90,
        0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0, 0,0,0,0,0,0,0,0
    };
    const auto context=reinterpret_cast<uintptr_t>(&scratch);
    const uintptr_t cleanup=base+cleanup_rva, resume=base+cut_rva+6;
    std::memcpy(code+31,&context,8);
    std::memcpy(code+39,&cleanup,8);
    std::memcpy(code+47,&resume,8);
    std::memcpy(gate,code,sizeof code);
    DWORD protection=0, ignored=0;
    auto site=reinterpret_cast<unsigned char*>(base+cut_rva);
    if(!VirtualProtect(gate,4096,PAGE_EXECUTE_READ,&protection)||
       !VirtualProtect(site,6,PAGE_EXECUTE_READWRITE,&protection)) {
        VirtualFree(gate,0,MEM_RELEASE);
        return false;
    }
    FlushInstructionCache(GetCurrentProcess(),gate,sizeof code);
    unsigned char jump[]={0xe9,0,0,0,0,0x90};
    const auto displacement=static_cast<int32_t>(reinterpret_cast<uintptr_t>(gate)-(base+cut_rva+5));
    std::memcpy(jump+1,&displacement,4);
    std::memcpy(site,jump,sizeof jump);
    FlushInstructionCache(GetCurrentProcess(),site,sizeof jump);
    VirtualProtect(site,6,protection,&ignored);
    render=reinterpret_cast<Draw>(base+entry_rva);
    return true;
}
}
}
