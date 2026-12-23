#pragma once
#include <cstdint>
namespace ssc_challenge {
struct SilentGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr SilentGuard silent_guards[]={
{0x946760,328,0x1bacf29d7e9c370cULL},
{0x1e8ef0,51,0x60b29e8d4b31e0beULL},
{0x1e8e80,110,0x724e6d7f581c1810ULL},
{0x3b0f50,111,0xf6690919930ba664ULL},
{0x945540,114,0x24bf3c880aa97fd6ULL},
{0x3b0fc0,69,0x15086c457c6b6b33ULL},
{0x81a344,94,0xdf762f0024e8d690ULL},
};
template<class Read>bool validate_silent_drafts(uintptr_t base,Read read){for(const auto& g:silent_guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
