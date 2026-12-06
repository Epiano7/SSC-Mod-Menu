#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x818fd0,5540,0xea121d62199840baULL},
 {0x81ade0,1495,0xa1798e2ced4abcb2ULL},
};
}
