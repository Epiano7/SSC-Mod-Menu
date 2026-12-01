#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x482e80,390,0xa99dd963f34048d8ULL},
 {0x746340,6181,0xf8823ec3a3424714ULL},
};
}
