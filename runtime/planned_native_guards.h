#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e0c10,1281,0x589602b66b3c25aaULL},
{0x223c80,1201,0xae7a1e96ab62a259ULL},
{0x2eaea0,5756,0xbaf8def0f9ceb0b2ULL},
{0x224140,819,0x8fa17202f982ec1bULL},
{0x9b4810,808,0x56bd6f678b38b7caULL},
{0x31c130,4476,0x380d70c316bce219ULL},
{0x31d2b0,242,0x20574f9ae24248f7ULL},
{0x3447c0,182,0xb3ea269716e60c54ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
