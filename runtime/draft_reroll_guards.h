#pragma once
#include <cstdint>
namespace ssc_challenge {
struct RerollGuard {uint32_t rva,size;uint64_t hash;};
inline constexpr RerollGuard reroll_guards[]={
{0x3dc710,10386,0x9fb0bc6ea0eda90cULL},
{0x9287c0,23750,0x850fdc539e79a5f7ULL},
};
}
