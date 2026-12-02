#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3be178,17,0x42bc2994213fbcbaULL},
{0x3db5fd,17,0xc7a970f723560aabULL},
{0x3f98a4,17,0x946d9b448e113845ULL},
{0x405a54,17,0x84eff605dc6776d7ULL},
{0x3db783,17,0x009bc34023c50fc3ULL},
{0x4127b6,17,0x02d00e3bb86983b7ULL},
{0x412830,7,0x439daeed029decd8ULL},
{0x408ef0,12832,0xea90e21aa7b3f553ULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
