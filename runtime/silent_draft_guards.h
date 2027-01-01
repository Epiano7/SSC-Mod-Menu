#pragma once
#include <cstdint>
namespace ssc_challenge {
struct SilentGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr SilentGuard silent_guards[]={
{0x948200,328,0xc7afcdb57814f216ULL},
{0x1e97c0,51,0x60b29e8d4b31e0beULL},
{0x1e9750,110,0x724e6d7f581c1810ULL},
{0x3b25d0,111,0xf6690919930ba664ULL},
{0x946fe0,114,0x207e5899bc9de8eeULL},
{0x3b2640,69,0x15086c457c6b6b33ULL},
{0x819654,94,0x4d204e7412dda1f9ULL},
};
template<class Read>bool validate_silent_drafts(uintptr_t base,Read read){for(const auto& g:silent_guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
