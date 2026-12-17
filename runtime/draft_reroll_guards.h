#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dc0a0,10386,0xfe896634d826959dULL},
{0x928f60,23878,0xc2a3151a058f32d8ULL},
};
}
