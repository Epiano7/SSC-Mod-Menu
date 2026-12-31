#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e37f0,62,0x346bb2d24e69bee8ULL},
{0x7e382e,57,0xbf3cc18073f358a1ULL},
{0x7e3867,176,0x39547fab4fa3ca0eULL},
{0x7e3917,374,0x493b56d32ff1f5b2ULL},
{0x7e3a8d,49,0x0c7ebf4ae70879afULL},
{0x7e3abe,364,0x3199b9f0021e230fULL},
{0x7e3c2a,359,0x5799a46aade240f9ULL},
{0x7e3d91,27,0x4de70ec4220586a3ULL},
{0x7e3dac,1046,0x1c10f2a244373c3bULL},
{0x7e41c2,10,0x34057d276777a889ULL},
{0x7e41cc,24,0x13aeb10cc56cba11ULL},
{0x7e41e4,92,0x489e576afecd5d7bULL},
{0x945510,82,0x3bcb2c995069102cULL},
{0x945562,87,0x074cc87324fad16aULL},
{0x9455b9,17,0x3b824ea7c4913348ULL},
{0x9455ca,946,0x432083440792c421ULL},
{0x94597c,119,0x891357186e97c590ULL},
{0x9459f3,12,0x4cecf72f5366572dULL},
{0x948720,49,0x173215fe702f42a3ULL},
{0x948751,117,0x2f8eacb437b68e17ULL},
{0x9487c6,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x4842e0,387,0x9ab1876c0fa063f5ULL};
}
