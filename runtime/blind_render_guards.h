#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bef7b,17,0x7db322e732414df6ULL},
{0x3dc3ed,17,0xc5a9f417777cc10bULL},
{0x3fa66e,17,0x329d461eca77c6faULL},
{0x4067b4,17,0xbf7f5dd885c7bee7ULL},
{0x3dc573,17,0x009bc34023c50fc3ULL},
{0x4134d6,17,0x99b7d560ed526775ULL},
{0x413550,7,0xccb119e8c9375910ULL},
{0x409c40,12832,0xe07abf987c3f2381ULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
