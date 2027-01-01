#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x818df0,5540,0x4c448e1c20183516ULL},
 {0x81ac00,1495,0x21a5ff11d65d80e3ULL},
};
}
