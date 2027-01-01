#pragma once
#include <cstdint>
namespace ssc_challenge {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard action_guards[]={
{0x7e4210,62,0x346bb2d24e69bee8ULL},
{0x7e424e,57,0xe1a9bc4264c0f18aULL},
{0x7e4287,176,0x815a2eb62d2bc9beULL},
{0x7e4337,374,0x85f05a310666393dULL},
{0x7e44ad,49,0x287ed0613a02ab41ULL},
{0x7e44de,364,0xd64951da1887c621ULL},
{0x7e464a,346,0xb511867cc5549336ULL},
{0x7e47a4,27,0x4de70ec4220586a3ULL},
{0x7e47bf,1046,0x3a85bf41318faae1ULL},
{0x7e4bd5,10,0x34057d276777a889ULL},
{0x7e4bdf,21,0x4033311dbd0c917dULL},
{0x7e4bf4,92,0xac7ad67966c72b6cULL},
{0x946510,82,0xd93cc5c8e840ea6cULL},
{0x946562,87,0x074cc87324fad16aULL},
{0x9465b9,17,0x3b824ea7c4913348ULL},
{0x9465ca,946,0x672a262ad93bfa8bULL},
{0x94697c,119,0x17e87370148f14e8ULL},
{0x9469f3,12,0x4cecf72f5366572dULL},
{0x949720,49,0x173215fe702f42a3ULL},
{0x949751,117,0x2f8eacb437b68e17ULL},
{0x9497c6,25,0xf0b43a67e9ea2f18ULL}
};
inline constexpr Guard text_guard={0x484c60,387,0x67453148ac7c6c8eULL};
}
