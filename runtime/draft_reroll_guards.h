#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dbad0,10386,0x4366c983ebc1ce07ULL},
{0x929790,23782,0x32a0bca5627732e5ULL},
};
}
