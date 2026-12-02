#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3db2b0,10386,0xfd17a5cea15f7f07ULL},
{0x927a90,23558,0x8c63621f148c28d6ULL},
};
}
