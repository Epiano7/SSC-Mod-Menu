#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x819db0,5540,0xd2069fb588cb64cbULL},
 {0x81bbc0,1495,0xe68dcc4f55c1f6d6ULL},
};
}
