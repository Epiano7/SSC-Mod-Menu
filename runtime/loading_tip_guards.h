#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x4850f0,390,0x416b3822ade17cf2ULL},
 {0x744e90,6181,0xe54e3d7d8a10d271ULL},
};
}
