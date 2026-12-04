#pragma once
#include <cstdint>
namespace ssc_challenge {
struct SilentGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr SilentGuard silent_guards[]={
{0x9445f0,328,0x8ec6fd2606a78bb6ULL},
{0x1e7da0,41,0x6afc1924becc3ad5ULL},
{0x1e7d30,110,0x724e6d7f581c1810ULL},
{0x3b0310,111,0xf6690919930ba664ULL},
{0x9433d0,114,0xeb346ce992d7f49cULL},
{0x3b0380,69,0x15086c457c6b6b33ULL},
{0x818384,94,0xdf762f0024e8d690ULL},
};
template<class Read>bool validate_silent_drafts(uintptr_t base,Read read){for(const auto& g:silent_guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
