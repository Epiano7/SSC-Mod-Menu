#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7da9f0,271,0x5c8ae1d2ec00ddacULL},
{0x3bbc20,56,0x03e71bb9e280ea2aULL},
{0x1da0e0,92,0x01a8206548016ad6ULL},
{0x3e3030,360,0xe4bd8f84f7dcd5a5ULL},
{0x3e3456,278,0xc9b4412722f014d8ULL},
{0x3bbd95,27,0x1e8ea31ea0a6ec70ULL},
{0x3dd374,43,0xcbd4db743bd316b4ULL},
{0x8193c8,26,0x250f4595239e58a8ULL},
{0x7e0ca0,124,0xe95ec07461419251ULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e33e0,95,0x5fa645a319db7913ULL},
{0x3e371e,240,0x68684f23c169983bULL},
{0x946400,266,0x34bd47482f991b3aULL},
{0x927570,72,0x1aa7afbf570b6857ULL},
{0x3b2400,175,0x008876da6e776ec1ULL},
{0x1b2660,140,0x948c8e49ab3c7063ULL},
{0x2dd000,311,0x6810aa99ee6c66fcULL},
};
}
