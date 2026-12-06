#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x483b90,390,0xffc719abc3f10b65ULL},
 {0x7470f0,6181,0xf68fe7f482df4592ULL},
};
}
