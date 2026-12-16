#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x819580,5540,0x4a5124028a009110ULL},
 {0x81b390,1495,0x3b7a120e205da190ULL},
};
}
