#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x8190c0,5540,0x8f5fba5852dc2450ULL},
 {0x81aed0,1495,0x7c781c8ac8973b17ULL},
};
}
