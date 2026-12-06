#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e4730,62,0x5eae491bbb6ad818ULL},
{0x7e476e,57,0x384e93ffc6397505ULL},
{0x7e47a7,176,0x39547fab4fa3ca0eULL},
{0x7e4857,374,0x8a92c905ae37f4eeULL},
{0x7e49cd,49,0x0c7ebf4ae70879afULL},
{0x7e49fe,364,0x3d4724b2ab60c028ULL},
{0x7e4b6a,359,0xc5f4d17ab259a136ULL},
{0x7e4cd1,27,0x4de70ec4220586a3ULL},
{0x7e4cec,1046,0x257f2963e37a8847ULL},
{0x7e5102,10,0x34057d276777a889ULL},
{0x7e510c,24,0x13aeb10cc56cba11ULL},
{0x7e5124,92,0x9db6636e688dc842ULL},
{0x943fd0,82,0xc2fc7f300581c0aeULL},
{0x944022,87,0x074cc87324fad16aULL},
{0x944079,17,0x3b824ea7c4913348ULL},
{0x94408a,946,0x8b7d297f68a0996bULL},
{0x94443c,119,0x5eb741fd7aa5cd3eULL},
{0x9444b3,12,0x4cecf72f5366572dULL},
{0x9471e0,49,0x173215fe702f42a3ULL},
{0x947211,117,0x2f8eacb437b68e17ULL},
{0x947286,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x483a00,387,0x52774dfde4992d5fULL};
}
