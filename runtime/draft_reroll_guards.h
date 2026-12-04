#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dae00,10386,0xd3e55af0029e2e15ULL},
{0x9276e0,23638,0xe5916805903a47f0ULL},
};
}
