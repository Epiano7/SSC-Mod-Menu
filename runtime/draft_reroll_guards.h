#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3db930,10386,0x7c8bb0e7e2652a26ULL},
{0x929410,23782,0x08b5c248cb4dac10ULL},
};
}
