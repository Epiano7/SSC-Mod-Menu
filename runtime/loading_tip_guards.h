#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x4831d0,390,0x24abfba25831f73dULL},
 {0x746690,6181,0xfc274f4d457b0499ULL},
};
}
