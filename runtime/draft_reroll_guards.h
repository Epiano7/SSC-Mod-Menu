#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dbda0,10386,0xded8aee4d53fc023ULL},
{0x9288a0,23638,0xf1dacbddee121810ULL},
};
}
