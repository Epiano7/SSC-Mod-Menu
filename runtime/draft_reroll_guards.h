#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3daf20,10386,0xf3f5d12c9f361469ULL},
{0x9275c0,23558,0x962390bb58a774dfULL},
};
}
