#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e1b70,1429,0x59ea4f9a0c318bb7ULL},
{0x225920,1201,0xff1de06442bc70ccULL},
{0x2ecb20,5836,0x8025aefc97b9a82bULL},
{0x225de0,819,0x0b034ce1fae4d03aULL},
{0x9b87a0,808,0x89f0a1b46e56f9f6ULL},
{0x31def0,4476,0x9b12e3be17924805ULL},
{0x31f070,242,0x627f4dc16e2acc6cULL},
{0x346570,182,0xcaa83df433742488ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
