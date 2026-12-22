#pragma once
#include "cosmetic_adapter.h"
namespace ssc_planned_native {
struct Guard {uint32_t rva,size;uint64_t hash;};
// Reviewed against Steam build 26346222. These feature guards are checked before
// any name/chat hooks; the existing compatibility manifest remains unchanged.
inline constexpr Guard guards[]={
{0x7e27c0,1429,0x1cac9524594fdfeaULL},
{0x224ea0,1201,0xc8e6b347c731862fULL},
{0x2eb7e0,5756,0x17ebdbdcbc6e3fe4ULL},
{0x225360,819,0xb280ddf4899774e3ULL},
{0x9b6990,808,0x1c36fa27f1d85764ULL},
{0x31cbc0,4476,0x0b99633de1c7f609ULL},
{0x31dd40,242,0xf7df1ac277e4446cULL},
{0x345260,182,0xccf605f36c7ada77ULL}
};
inline bool kos=false,commands=false,tts=false;
inline bool check(uintptr_t base,const Guard& g){std::vector<unsigned char> bytes(g.size);if(!ssc_names::read_bytes(base+g.rva,bytes.data(),bytes.size()))return false;uint64_t h=14695981039346656037ULL;for(auto c:bytes)h=(h^c)*1099511628211ULL;return h==g.hash;}
inline void initialize(uintptr_t base){kos=check(base,guards[0]);commands=check(base,guards[1])&&check(base,guards[2])&&check(base,guards[3])&&check(base,guards[4]);tts=check(base,guards[4])&&check(base,guards[5])&&check(base,guards[6])&&check(base,guards[7]);}
}
