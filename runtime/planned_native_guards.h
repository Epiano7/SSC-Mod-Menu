#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e1100,1429,0xca4ed447d2b430aaULL},
{0x2258a0,1201,0x2944de00cc6c3f54ULL},
{0x2ec390,5836,0x3f3c336a67f0cc8aULL},
{0x225d60,819,0x694548bd12bfe3b7ULL},
{0x9b7560,808,0xc395b035cd2aa678ULL},
{0x31d740,4476,0x80a7ed29b94712f8ULL},
{0x31e8c0,242,0xb2656ffc20be6cbbULL},
{0x345df0,182,0x5479bd6a3980c4f7ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
