#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e3500,62,0x5b720753b0382698ULL},
{0x7e353e,57,0x28db04abc49b54dfULL},
{0x7e3577,176,0x39547fab4fa3ca0eULL},
{0x7e3627,374,0xfa3bb950605e9662ULL},
{0x7e379d,49,0x0c7ebf4ae70879afULL},
{0x7e37ce,364,0x9db2b91b0ab52bc0ULL},
{0x7e393a,359,0x3692822a120e455eULL},
{0x7e3aa1,27,0x4de70ec4220586a3ULL},
{0x7e3abc,1046,0x2f63fc38739204bdULL},
{0x7e3ed2,10,0x34057d276777a889ULL},
{0x7e3edc,24,0x13aeb10cc56cba11ULL},
{0x7e3ef4,92,0x37bd7be67f17b15cULL},
{0x942dc0,82,0x439ef575ade65ee1ULL},
{0x942e12,87,0x074cc87324fad16aULL},
{0x942e69,17,0x3b824ea7c4913348ULL},
{0x942e7a,946,0x62c560d82b7d3dffULL},
{0x94322c,119,0x930b9f09d06f38e9ULL},
{0x9432a3,12,0x4cecf72f5366572dULL},
{0x945fd0,49,0x173215fe702f42a3ULL},
{0x946001,117,0x2f8eacb437b68e17ULL},
{0x946076,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x4829e0,387,0x334c25699a97ccfaULL};
}
