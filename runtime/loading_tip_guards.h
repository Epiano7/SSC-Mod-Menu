#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x4837c0,390,0xf1ad65e2afd12aacULL},
 {0x746f00,6181,0x91c6cac014b38f9bULL},
};
}
