#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e5140,62,0x346bb2d24e69bee8ULL},
{0x7e517e,57,0x686e03ef1f9d422eULL},
{0x7e51b7,176,0x39547fab4fa3ca0eULL},
{0x7e5267,374,0x4c7511032711bcd9ULL},
{0x7e53dd,49,0x0c7ebf4ae70879afULL},
{0x7e540e,364,0xd99208d88b08cc90ULL},
{0x7e557a,359,0xc279e46ff29ad6d9ULL},
{0x7e56e1,27,0x4de70ec4220586a3ULL},
{0x7e56fc,1046,0x706e21c07c54c7f6ULL},
{0x7e5b12,10,0x34057d276777a889ULL},
{0x7e5b1c,24,0x13aeb10cc56cba11ULL},
{0x7e5b34,92,0x1b58f725bcdfaab3ULL},
{0x944bb0,82,0x2673ed20a6454ebcULL},
{0x944c02,87,0x074cc87324fad16aULL},
{0x944c59,17,0x3b824ea7c4913348ULL},
{0x944c6a,946,0x4f07c8652f234274ULL},
{0x94501c,119,0xe428aba60306b397ULL},
{0x945093,12,0x4cecf72f5366572dULL},
{0x947dc0,49,0x173215fe702f42a3ULL},
{0x947df1,117,0x2f8eacb437b68e17ULL},
{0x947e66,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x483630,387,0xc4bc46b767efb7ffULL};
}
