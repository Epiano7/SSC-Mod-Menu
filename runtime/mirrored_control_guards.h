#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x818170,5540,0xc4d47e16e9fa79ffULL},
 {0x819f80,1495,0xa7dab9362a67a47bULL},
};
}
