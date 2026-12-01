#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bde08,17,0x1b3f624ed439139aULL},
{0x3db26d,17,0x125ae00f1fd0f91cULL},
{0x3f9553,17,0xbfdd39e5e130feeeULL},
{0x405704,17,0x84eff605dc6776d7ULL},
{0x3db3f3,17,0x009bc34023c50fc3ULL},
{0x412466,17,0xcad16b8d7bfa6772ULL},
{0x4124e0,7,0x8f81e8413abe02fbULL},
{0x408ba0,12832,0x8376104cb98c682aULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
