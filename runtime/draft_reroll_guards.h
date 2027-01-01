#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dce90,10386,0x577d4eb6f0114c5aULL},
{0x929550,23750,0xc6b96e3333780309ULL},
};
}
