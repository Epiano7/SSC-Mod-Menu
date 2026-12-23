#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e54f0,62,0x346bb2d24e69bee8ULL},
{0x7e552e,57,0xbd026cbb78751082ULL},
{0x7e5567,176,0x39547fab4fa3ca0eULL},
{0x7e5617,374,0x17c491972081b1b2ULL},
{0x7e578d,49,0x0c7ebf4ae70879afULL},
{0x7e57be,364,0x9a2ad38a52222163ULL},
{0x7e592a,359,0xf7ade972c32a1ff8ULL},
{0x7e5a91,27,0x4de70ec4220586a3ULL},
{0x7e5aac,1046,0x6cb15d8a1fd84ba4ULL},
{0x7e5ec2,10,0x34057d276777a889ULL},
{0x7e5ecc,24,0x13aeb10cc56cba11ULL},
{0x7e5ee4,92,0x5f8225aa9985f44cULL},
{0x944f30,82,0xeb2b9aaaf1bbc58cULL},
{0x944f82,87,0x074cc87324fad16aULL},
{0x944fd9,17,0x3b824ea7c4913348ULL},
{0x944fea,946,0x0ac29cc8892edfb3ULL},
{0x94539c,119,0xd64f41d3ea3055c0ULL},
{0x945413,12,0x4cecf72f5366572dULL},
{0x948140,49,0x173215fe702f42a3ULL},
{0x948171,117,0x2f8eacb437b68e17ULL},
{0x9481e6,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x483930,387,0xf33e0cc3f8a7136cULL};
}
