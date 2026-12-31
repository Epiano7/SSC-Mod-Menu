#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x484470,390,0xb0650111fb711e1dULL},
 {0x7442f0,6181,0x3a1670bc48d44218ULL},
};
}
