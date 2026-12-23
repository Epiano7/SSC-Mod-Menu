#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x483ac0,390,0x3760f2e7d0ba7ac3ULL},
 {0x747220,6181,0x7bd69be44445c6e3ULL},
};
}
