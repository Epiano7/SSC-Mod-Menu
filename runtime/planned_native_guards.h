#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e1890,1429,0xd17b8fad77587eedULL},
{0x225910,1201,0x361be8163ef5bc76ULL},
{0x2ecb00,5836,0xaa59e1d0dfab2592ULL},
{0x225dd0,819,0x8a8277c2d07dc345ULL},
{0x9b82e0,808,0xbc401b5775ae4e31ULL},
{0x31deb0,4476,0xd6133d14b0fd275eULL},
{0x31f030,242,0xc3939357425b0fa1ULL},
{0x346530,182,0xab7ca9e916654eb7ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
