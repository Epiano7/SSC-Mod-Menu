#pragma once
#include <cstdint>
namespace ssc_challenge {
struct SilentGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr SilentGuard silent_guards[]={
{0x944950,328,0xff13d74124a7e105ULL},
{0x1e7b40,41,0x6afc1924becc3ad5ULL},
{0x1e7ad0,110,0x724e6d7f581c1810ULL},
{0x3b07a0,111,0xf6690919930ba664ULL},
{0x943730,114,0xe60f0a2e497e596eULL},
{0x3b0810,69,0x15086c457c6b6b33ULL},
{0x818704,94,0x6bb4021214da6cc8ULL},
};
template<class Read>bool validate_silent_drafts(uintptr_t base,Read read){for(const auto& g:silent_guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
