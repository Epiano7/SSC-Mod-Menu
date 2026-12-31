#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e3a80,62,0x346bb2d24e69bee8ULL},
{0x7e3abe,57,0xe424e51bff34ca4fULL},
{0x7e3af7,176,0x39547fab4fa3ca0eULL},
{0x7e3ba7,374,0x1b7e15393f1a3474ULL},
{0x7e3d1d,49,0x0c7ebf4ae70879afULL},
{0x7e3d4e,364,0xa5a3a849ace7c924ULL},
{0x7e3eba,359,0x843d80b8382a61f5ULL},
{0x7e4021,27,0x4de70ec4220586a3ULL},
{0x7e403c,1046,0x55385465edd53985ULL},
{0x7e4452,10,0x34057d276777a889ULL},
{0x7e445c,24,0x13aeb10cc56cba11ULL},
{0x7e4474,92,0x33e169c9eb875aa5ULL},
{0x945780,82,0xbc0e313f55105d7cULL},
{0x9457d2,87,0x074cc87324fad16aULL},
{0x945829,17,0x3b824ea7c4913348ULL},
{0x94583a,946,0x787e716271dbbae7ULL},
{0x945bec,119,0xf6fc6ea873a0347bULL},
{0x945c63,12,0x4cecf72f5366572dULL},
{0x948990,49,0x173215fe702f42a3ULL},
{0x9489c1,117,0x2f8eacb437b68e17ULL},
{0x948a36,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x4844e0,387,0x2eb816fa92a2be3aULL};
}
