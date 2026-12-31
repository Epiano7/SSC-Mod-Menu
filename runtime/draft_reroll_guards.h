#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dc5a0,10386,0xd86895f21469a7c8ULL},
{0x928550,23750,0x6d56c049dd2d9d9bULL},
};
}
