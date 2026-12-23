#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e2b70,1429,0x19786b238f959745ULL},
{0x224fb0,1201,0x247a499562b3026dULL},
{0x2eb920,5756,0xcc6a0a4324c8c8ccULL},
{0x225470,819,0x1a7d2b62bf86ddd9ULL},
{0x9b6d10,808,0x90b8da6978f7ab98ULL},
{0x31ccf0,4476,0x5efa4b6ebb0f0b9fULL},
{0x31de70,242,0x651537dafeccd947ULL},
{0x345390,182,0xccf605f36c7ada77ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
