#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e36e0,62,0xcafe3a45e3b38ae5ULL},
{0x7e371e,57,0x213132f8d6fea395ULL},
{0x7e3757,176,0x39547fab4fa3ca0eULL},
{0x7e3807,374,0x78188e0f26ab3efeULL},
{0x7e397d,49,0x0c7ebf4ae70879afULL},
{0x7e39ae,364,0x6162a756501300d5ULL},
{0x7e3b1a,359,0x5c971d59c7b15ccfULL},
{0x7e3c81,27,0x4de70ec4220586a3ULL},
{0x7e3c9c,1046,0xddc8c5854ad46b4fULL},
{0x7e40b2,10,0x34057d276777a889ULL},
{0x7e40bc,24,0x13aeb10cc56cba11ULL},
{0x7e40d4,92,0xaae49b1e28908f65ULL},
{0x942c50,82,0x662d82f58f67925eULL},
{0x942ca2,87,0x074cc87324fad16aULL},
{0x942cf9,17,0x3b824ea7c4913348ULL},
{0x942d0a,946,0xcf7aa94222fc057fULL},
{0x9430bc,119,0x0b7234466f5229bcULL},
{0x943133,12,0x4cecf72f5366572dULL},
{0x945e60,49,0x173215fe702f42a3ULL},
{0x945e91,117,0x2f8eacb437b68e17ULL},
{0x945f06,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x482cf0,387,0xa6a3747122256dbdULL};
}
