#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e1dc0,1409,0x419121ee3b552cf0ULL},
{0x224bf0,1201,0x3c6c308280cd11a0ULL},
{0x2ebe50,5756,0xabd20d0a4b5e4acbULL},
{0x2250b0,819,0xb37ff18687a462ddULL},
{0x9b5a40,808,0x1e46117f5ccc1973ULL},
{0x31d0e0,4476,0xeb7a8f0d6cbafb14ULL},
{0x31e260,242,0xfb5cb8c35b2ffe77ULL},
{0x345770,182,0xb3ea269716e60c54ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
