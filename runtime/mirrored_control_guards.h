#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x817df0,5540,0xb4579d5538e24058ULL},
 {0x819c00,1495,0xde423cdc6c2ca37bULL},
};
}
