#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e0e70,1429,0x60663e2221fefdfdULL},
{0x225810,1201,0x529245d01b1387d1ULL},
{0x2ec270,5836,0xa4b9b87a956aeb5fULL},
{0x225cd0,819,0x548e20f622b364d6ULL},
{0x9b72f0,808,0x6cee0b7339f9ea50ULL},
{0x31d620,4476,0x3e0dc85d3818704dULL},
{0x31e7a0,242,0x1020635074ad2ba1ULL},
{0x345cd0,182,0x5479bd6a3980c4f7ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
