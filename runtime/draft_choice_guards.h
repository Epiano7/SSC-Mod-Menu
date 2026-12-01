#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7da080,271,0xb3c98ca3f3adfc7eULL},
{0x3b9d60,56,0x5d5991c6bc168e4bULL},
{0x1d83c0,92,0x4d5372bc8c5ea9deULL},
{0x3e10c0,360,0x6ba6cef122a25cedULL},
{0x3e14e6,278,0x449fffd3a23d1caeULL},
{0x3b9ed5,27,0xaed022fafc5d5afeULL},
{0x3db404,43,0x1174d093c17382daULL},
{0x818238,26,0x53ab4e3b487d7229ULL},
{0x7e02a0,124,0x7d551aad6a72396bULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e1470,95,0x08a34107b52671aaULL},
{0x3e17ae,240,0xfeac14c367345b22ULL},
{0x942b40,266,0x5acb9d4c985ec801ULL},
{0x925670,72,0xae117eb1985ce94bULL},
{0x3b0560,175,0x008876da6e776ec1ULL},
{0x1b0750,140,0x948c8e49ab3c7063ULL},
{0x2db680,311,0x46164bb511dd48e2ULL},
};
}
