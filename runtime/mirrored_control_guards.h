#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x819640,5540,0xe948d21214ff6e59ULL},
 {0x81b450,1495,0xf5074c1a34002cbcULL},
};
}
