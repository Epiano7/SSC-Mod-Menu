#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e3b30,62,0x75c797dd25b9d935ULL},
{0x7e3b6e,57,0x27007bb0caa51ce9ULL},
{0x7e3ba7,176,0x39547fab4fa3ca0eULL},
{0x7e3c57,374,0x0df5c1b584279aa0ULL},
{0x7e3dcd,49,0x0c7ebf4ae70879afULL},
{0x7e3dfe,364,0xf8244e277ea14061ULL},
{0x7e3f6a,359,0x33ed3ce02d26bc07ULL},
{0x7e40d1,27,0x4de70ec4220586a3ULL},
{0x7e40ec,1046,0xbc4b48ca1fe7c12aULL},
{0x7e4502,10,0x34057d276777a889ULL},
{0x7e450c,24,0x13aeb10cc56cba11ULL},
{0x7e4524,92,0xacafb90048142dd6ULL},
{0x943120,82,0xbd1d721aad151f8cULL},
{0x943172,87,0x074cc87324fad16aULL},
{0x9431c9,17,0x3b824ea7c4913348ULL},
{0x9431da,946,0xa63220bb2b944066ULL},
{0x94358c,119,0xbf6fbf82f9e908cbULL},
{0x943603,12,0x4cecf72f5366572dULL},
{0x946330,49,0x173215fe702f42a3ULL},
{0x946361,117,0x2f8eacb437b68e17ULL},
{0x9463d6,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x483040,387,0xb339abe99d96ea49ULL};
}
