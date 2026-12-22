#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x819a40,5540,0x929ee6c8053927b5ULL},
 {0x81b850,1495,0x28679fc6399256eeULL},
};
}
