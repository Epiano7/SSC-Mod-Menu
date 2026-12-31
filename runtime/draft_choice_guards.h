#pragma once
#include "challenge_guards.h"
namespace ssc_challenge {
// Reviewed native syringe eligibility, normal pending mutation command,
// skill-view gates and the existing action request path for build 26668384.
// Existing compatibility fingerprints are unchanged.
inline constexpr Guard choice_guards[]={
{0x7da260,271,0x876470614dad8c97ULL},
{0x3bb4e0,56,0xdee04383626da803ULL},
{0x1da070,92,0x758ff21c7203a9a6ULL},
{0x3e28b0,360,0xf687e6bc299a8565ULL},
{0x3e2cd6,278,0x7c591ace8a187689ULL},
{0x3bb655,27,0x44f4be36881bd859ULL},
{0x3dcbf4,43,0x855e9ab95bafef4fULL},
{0x818ef8,26,0x250f4595239e58a8ULL},
{0x7e0510,124,0x29d214ae07d02218ULL},
// Native bonus cap, profile update, and queued mutation consumer.
{0x3e2c60,95,0x89553a0e11cc6876ULL},
{0x3e2f9e,240,0x75f6c9b81de5a627ULL},
{0x945670,266,0x8ec6d7befb842c61ULL},
{0x9267e0,72,0x8ca52e22bd5d67d8ULL},
{0x3b1cc0,175,0x008876da6e776ec1ULL},
{0x1b2380,140,0x948c8e49ab3c7063ULL},
{0x2dc990,311,0xd6604fed1c680660ULL},
};
}
