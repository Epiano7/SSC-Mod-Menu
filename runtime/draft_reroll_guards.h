#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dd190,10386,0x2827013a0b90c4a0ULL},
{0x929a10,23750,0x5519f34dd7fc0897ULL},
};
}
