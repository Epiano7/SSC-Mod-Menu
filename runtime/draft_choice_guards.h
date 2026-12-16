#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7db570,271,0xbd52291aee169db2ULL},
{0x3baef0,56,0x3fb766f491deee89ULL},
{0x1d9760,92,0xbaf5e06cf64f6cd7ULL},
{0x3e2240,360,0xc565408124c11d5dULL},
{0x3e2666,278,0x8d9bcc0fc17a6b3cULL},
{0x3bb065,27,0x9a90d43ff6f2ae7fULL},
{0x3dc584,43,0x6d402546baa9ba71ULL},
{0x819b58,26,0x021483195165c921ULL},
{0x7e17b0,124,0xddb7a03aeb11174eULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e25f0,95,0x252dae76f08d51ecULL},
{0x3e292e,240,0xe7dc8d41bf09094eULL},
{0x944470,266,0xad4096552c5ad25dULL},
{0x926ec0,72,0x5d7698ef0ff5a0d3ULL},
{0x3b16d0,175,0x008876da6e776ec1ULL},
{0x1b1a70,140,0x948c8e49ab3c7063ULL},
{0x2dc590,311,0x4fe6c31c34e7c5b2ULL},
};
}
