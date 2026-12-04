#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7d9df0,271,0x7d2e0f38c053aa9aULL},
{0x3b9c40,56,0xf1b63566139b27faULL},
{0x1d8750,92,0xaffd0eb384c5d8a7ULL},
{0x3e0fa0,360,0x4bf7cff48c733c70ULL},
{0x3e13c6,278,0xe263f71c56604265ULL},
{0x3b9db5,27,0x307e68da1c90fcc1ULL},
{0x3db2e4,43,0x25624407a3df392dULL},
{0x8183c8,26,0x021483195165c921ULL},
{0x7e0020,124,0xad4daf5c5a7eef15ULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e1350,95,0x42cb43295e515a3fULL},
{0x3e168e,240,0x8560792f046ff6ebULL},
{0x942cb0,266,0xb2712b6e3e766c1dULL},
{0x925700,72,0xeef8315975ac9afbULL},
{0x3b0440,175,0x008876da6e776ec1ULL},
{0x1b0ae0,140,0x948c8e49ab3c7063ULL},
{0x2db460,311,0xb3e39952ab816dccULL},
};
}
