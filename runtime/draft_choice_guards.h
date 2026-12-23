#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7dbcd0,271,0xc2bea76c17869d80ULL},
{0x3ba8a0,56,0x94e54d81c29f79beULL},
{0x1d9830,92,0x1ab6b56c09ce981eULL},
{0x3e1c70,360,0xe209d3968a7cee65ULL},
{0x3e2096,278,0xcef414666b1d6afcULL},
{0x3baa15,27,0xcbe11fa4001b321dULL},
{0x3dbfb4,43,0xd47a67e49b41ec73ULL},
{0x81a388,26,0x021483195165c921ULL},
{0x7e1f80,124,0x13f858cf86db4bf6ULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e2020,95,0x257220c71198f73aULL},
{0x3e235e,240,0x3206daa9b20f60a3ULL},
{0x944e20,266,0x699fd5caa3f23281ULL},
{0x9277b0,72,0x23fbe083ce66ca68ULL},
{0x3b1080,175,0x008876da6e776ec1ULL},
{0x1b1b40,140,0x948c8e49ab3c7063ULL},
{0x2dbea0,311,0x1a76e5df6c583c09ULL},
};
}
