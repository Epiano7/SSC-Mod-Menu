#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x482b70,390,0x1b9bb29578970c2eULL},
 {0x746000,6181,0x5f32072208336685ULL},
};
}
