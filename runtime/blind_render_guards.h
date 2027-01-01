#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bfcbd,17,0x9c02a5b3f7d01d33ULL},
{0x3dd1dd,17,0xde830e5ccf8af2bbULL},
{0x3fb480,17,0x59491500bc1570e0ULL},
{0x4075f6,17,0x6a5aa5c73c5c7065ULL},
{0x3dd363,17,0x009bc34023c50fc3ULL},
{0x414316,17,0xeee05220c5c8903cULL},
{0x414390,7,0x0949e7ea0dcb580aULL},
{0x40aa80,12832,0xb7d87b1deef2c3abULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
