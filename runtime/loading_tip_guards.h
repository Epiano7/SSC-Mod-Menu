#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x483ef0,390,0x0f75e1e2be714471ULL},
 {0x747690,6181,0x69dd1d1aa1038a1dULL},
};
}
