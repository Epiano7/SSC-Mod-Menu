#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e23a0,1409,0xfa153fbd9658be18ULL},
{0x224cb0,1201,0x9d2289609184a220ULL},
{0x2ec000,5756,0x7478330be5cca2f9ULL},
{0x225170,819,0xac6e2e1fec48e912ULL},
{0x9b6530,808,0xf05bb26d1068f2b4ULL},
{0x31d3c0,4476,0x9b3130cf468149ffULL},
{0x31e540,242,0x9d65fdb2793a3accULL},
{0x345a50,182,0xb3ea269716e60c54ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
