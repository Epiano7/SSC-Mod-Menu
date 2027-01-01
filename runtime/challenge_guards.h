#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e44f0,62,0x346bb2d24e69bee8ULL},
{0x7e452e,57,0xbb2617c6a4a186bfULL},
{0x7e4567,176,0x815a2eb62d2bc9beULL},
{0x7e4617,374,0x5e15a1701e66b92aULL},
{0x7e478d,49,0x287ed0613a02ab41ULL},
{0x7e47be,364,0x40007d3476d89bb9ULL},
{0x7e492a,346,0x40f9dd4e5c9def2fULL},
{0x7e4a84,27,0x4de70ec4220586a3ULL},
{0x7e4a9f,1046,0x7ed57f366e4379a8ULL},
{0x7e4eb5,10,0x34057d276777a889ULL},
{0x7e4ebf,21,0x4033311dbd0c917dULL},
{0x7e4ed4,92,0x994169411617249cULL},
{0x9469d0,82,0xcf25a32882cec07cULL},
{0x946a22,87,0x074cc87324fad16aULL},
{0x946a79,17,0x3b824ea7c4913348ULL},
{0x946a8a,946,0x1f307cde622ea5feULL},
{0x946e3c,119,0x47d1df5be8c09fa0ULL},
{0x946eb3,12,0x4cecf72f5366572dULL},
{0x949be0,49,0x173215fe702f42a3ULL},
{0x949c11,117,0x2f8eacb437b68e17ULL},
{0x949c86,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x484f60,387,0x0d1ed57d376edc28ULL};
}
