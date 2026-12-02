#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e1250,1281,0x5e6e9af4e1a9ad80ULL},
{0x223e00,1204,0xe26df265d09878d6ULL},
{0x2eb2c0,5775,0xf4e2c0212a507728ULL},
{0x2242c0,819,0xbdd214b5cd4921f1ULL},
{0x9b4a10,808,0x3de68f9f0f986b6aULL},
{0x31c550,4472,0x51137ddb36131131ULL},
{0x31d6d0,242,0x77cd881c6b8031c7ULL},
{0x344c30,182,0x51a77932cf3b5760ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
