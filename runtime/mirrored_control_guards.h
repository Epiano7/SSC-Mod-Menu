#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x8186c0,5540,0x0e4ed3d3308524b8ULL},
 {0x81a4d0,1495,0xa9f17dd85d42e6edULL},
};
}
