#pragma once
#include <cstdint>
namespace ssc_blind_render {
struct Guard{uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
{0x3bdcdb,17,0x7db322e732414df6ULL},
{0x3db14d,17,0xc5a9f417777cc10bULL},
{0x3f93d1,17,0x927b3459f825b96dULL},
{0x405514,17,0xbf7f5dd885c7bee7ULL},
{0x3db2d3,17,0x009bc34023c50fc3ULL},
{0x412236,17,0x9360628d9b59fe62ULL},
{0x4122b0,7,0xd6c0ccb651b20511ULL},
{0x4089a0,12832,0x3d48bda4abed1cc7ULL},
};
template<class Read> bool validate(uintptr_t base,Read read){for(const auto& g:guards){uint64_t h=14695981039346656037ULL;for(uint32_t i=0;i<g.size;++i){unsigned char b=0;if(!read(base+g.rva+i,b))return false;h=(h^b)*1099511628211ULL;}if(h!=g.hash)return false;}return true;}
}
