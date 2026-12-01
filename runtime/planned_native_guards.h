#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e0e90,1281,0x1e5e05f4d5bb8bbfULL},
{0x223bc0,1204,0xf9637255cb182079ULL},
{0x2eb140,5775,0x068515720494ec99ULL},
{0x224080,819,0xa5f932c4014a1ceaULL},
{0x9b4550,808,0x0f55d5f1fe5b8bd7ULL},
{0x31c3d0,4472,0xea39df24190a044fULL},
{0x31d550,242,0x64b23878702f6bacULL},
{0x3448c0,182,0xcf83c330bb640c9cULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
