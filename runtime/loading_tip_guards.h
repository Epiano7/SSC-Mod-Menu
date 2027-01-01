#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x484df0,390,0x8f79ad67fb8cd104ULL},
 {0x744ba0,6181,0x8b9da499f26e1c9cULL},
};
}
