#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x484670,390,0x9d00b873356343e8ULL},
 {0x7445a0,6181,0x2afbc15843d747bbULL},
};
}
