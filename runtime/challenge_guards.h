#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e4d10,62,0x5eae491bbb6ad818ULL},
{0x7e4d4e,57,0x4ffdef7065c264baULL},
{0x7e4d87,176,0x39547fab4fa3ca0eULL},
{0x7e4e37,374,0xe73f22f71f0d75c8ULL},
{0x7e4fad,49,0x0c7ebf4ae70879afULL},
{0x7e4fde,364,0x5bd5e9a365ee2901ULL},
{0x7e514a,359,0xe8530ac16137f5a2ULL},
{0x7e52b1,27,0x4de70ec4220586a3ULL},
{0x7e52cc,1046,0xcf8b729231c259bcULL},
{0x7e56e2,10,0x34057d276777a889ULL},
{0x7e56ec,24,0x13aeb10cc56cba11ULL},
{0x7e5704,92,0xb9783daf3eb55aefULL},
{0x944770,82,0x25de10a2b1c3db7cULL},
{0x9447c2,87,0x074cc87324fad16aULL},
{0x944819,17,0x3b824ea7c4913348ULL},
{0x94482a,946,0x1606df7fbc543788ULL},
{0x944bdc,119,0xf9e66226fcd93f07ULL},
{0x944c53,12,0x4cecf72f5366572dULL},
{0x947980,49,0x173215fe702f42a3ULL},
{0x9479b1,117,0x2f8eacb437b68e17ULL},
{0x947a26,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x483d60,387,0xc316047972b11fcbULL};
}
