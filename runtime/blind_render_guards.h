#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3be80d,17,0xc4b72850229ab543ULL},
{0x3dbc7d,17,0xde830e5ccf8af2bbULL},
{0x3f9f20,17,0x59491500bc1570e0ULL},
{0x406096,17,0x6a5aa5c73c5c7065ULL},
{0x3dbe03,17,0x009bc34023c50fc3ULL},
{0x412db6,17,0xfb5de35aca487b82ULL},
{0x412e30,7,0xf24215dd85ad897dULL},
{0x409520,12832,0x1dcbd3bbf4e74b34ULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
