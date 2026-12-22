#pragma once
#include <cstdint>
namespace ssc_challenge {
struct SilentGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr SilentGuard silent_guards[]={
{0x9463e0,328,0xeb708cd330cfe24dULL},
{0x1e8e40,51,0x60b29e8d4b31e0beULL},
{0x1e8dd0,110,0x724e6d7f581c1810ULL},
{0x3b0e20,111,0xf6690919930ba664ULL},
{0x9451c0,114,0x18e4c6f280b5429dULL},
{0x3b0e90,69,0x15086c457c6b6b33ULL},
{0x819fd4,94,0xdf762f0024e8d690ULL},
};
template<class Read>bool validate_silent_drafts(uintptr_t base,Read read){for(const auto& g:silent_guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
