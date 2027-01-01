#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bffbd,17,0x9c02a5b3f7d01d33ULL},
{0x3dd4dd,17,0xde830e5ccf8af2bbULL},
{0x3fb780,17,0x59491500bc1570e0ULL},
{0x4078f6,17,0x6a5aa5c73c5c7065ULL},
{0x3dd663,17,0x009bc34023c50fc3ULL},
{0x414616,17,0xf4b7377adcd7382aULL},
{0x414690,7,0x3a1a6dddaf17dd95ULL},
{0x40ad80,12832,0x96994878a6b0d3ccULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
