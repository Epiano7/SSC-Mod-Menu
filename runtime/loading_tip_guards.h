#pragma once
#include <cstdint>
namespace ssc_loading_tips {
struct Guard {uint32_t rva,size;uint64_t hash;};
inline constexpr Guard guards[]={
 {0x483ef0,390,0xa21e38b901aefe6bULL},
 {0x747690,6181,0xc64c13fd18227fbbULL},
};
}
