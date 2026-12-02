#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7da420,271,0x6762434cd7e17683ULL},
{0x3ba0d0,56,0xaad24e14743627f7ULL},
{0x1d84e0,92,0xb85ae6487f9b7235ULL},
{0x3e1450,360,0xe05b8060799e56deULL},
{0x3e1876,278,0x0a5d000bc5f629c0ULL},
{0x3ba245,27,0x8d65f5a0a0d320edULL},
{0x3db794,43,0x002e5e8340519c6eULL},
{0x818748,26,0x53ab4e3b487d7229ULL},
{0x7e0660,124,0x0fdf25c4aba936dfULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e1800,95,0xc5432b48f83c7476ULL},
{0x3e1b3e,240,0xd46ca6e65b7dc53dULL},
{0x943010,266,0x6323848ee0c1b606ULL},
{0x925b40,72,0x6d00ecf512a82a4cULL},
{0x3b08d0,175,0x008876da6e776ec1ULL},
{0x1b0870,140,0x948c8e49ab3c7063ULL},
{0x2db800,311,0xd7fd0aa186039595ULL},
};
}
