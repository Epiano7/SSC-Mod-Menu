#pragma once
#include <cstdint>
namespace ssc_mirror {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x817c60,5540,0x82f7747c7cb07615ULL},
 {0x819a70,1495,0xe49a5df36d26eaf4ULL},
};
}
