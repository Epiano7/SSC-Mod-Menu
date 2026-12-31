#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x818920,5540,0x7f0e1977f3a6346eULL},
 {0x81a730,1495,0x8d4756a75bc8fc02ULL},
};
}
