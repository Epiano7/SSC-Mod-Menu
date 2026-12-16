#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dc0a0,10386,0xe521eb449f5807c3ULL},
{0x928ea0,23574,0x795cdf3b2015ca3cULL},
};
}
