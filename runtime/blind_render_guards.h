#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bf40d,17,0x9803abf4a01d89f3ULL},
{0x3dc8ed,17,0xde830e5ccf8af2bbULL},
{0x3fab90,17,0x59491500bc1570e0ULL},
{0x406d06,17,0x6a5aa5c73c5c7065ULL},
{0x3dca73,17,0x009bc34023c50fc3ULL},
{0x413a26,17,0x7f53256bd66490cdULL},
{0x413aa0,7,0xb459d263e8290d49ULL},
{0x40a190,12832,0x6f901946c445b8c4ULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
