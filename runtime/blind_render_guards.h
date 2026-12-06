#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bec7b,17,0x7db322e732414df6ULL},
{0x3dc0ed,17,0xc5a9f417777cc10bULL},
{0x3fa36e,17,0x329d461eca77c6faULL},
{0x4064b4,17,0xbf7f5dd885c7bee7ULL},
{0x3dc273,17,0x009bc34023c50fc3ULL},
{0x4131d6,17,0x06ae6d7f10622915ULL},
{0x413250,7,0x066dc0ed7229c2caULL},
{0x409940,12832,0x13b9bbaee0840eb3ULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
