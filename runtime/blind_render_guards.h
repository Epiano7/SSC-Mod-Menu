#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3be93d,17,0x9803abf4a01d89f3ULL},
{0x3dbe1d,17,0xde830e5ccf8af2bbULL},
{0x3fa0c0,17,0x59491500bc1570e0ULL},
{0x406236,17,0x6a5aa5c73c5c7065ULL},
{0x3dbfa3,17,0x009bc34023c50fc3ULL},
{0x412f56,17,0x5facaab2d8430391ULL},
{0x412fd0,7,0x0d5af4be61c20d2bULL},
{0x4096c0,12832,0xa735da3ef7aaec9fULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
