#pragma once
#include <cstdint>
namespace ssc_challenge {
struct SilentGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr SilentGuard silent_guards[]={
{0x946fb0,328,0xc000415215287450ULL},
{0x1e9740,51,0x60b29e8d4b31e0beULL},
{0x1e96d0,110,0x724e6d7f581c1810ULL},
{0x3b1b90,111,0xf6690919930ba664ULL},
{0x945d90,114,0x3472789e4ee60cc6ULL},
{0x3b1c00,69,0x15086c457c6b6b33ULL},
{0x818eb4,94,0x27cc16dffdbe1440ULL},
};
template<class Read>bool validate_silent_drafts(uintptr_t base,Read read){for(const auto& g:silent_guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
