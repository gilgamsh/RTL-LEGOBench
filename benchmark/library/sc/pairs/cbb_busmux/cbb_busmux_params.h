// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_busmux {
constexpr unsigned NUM = 3;
constexpr unsigned PLD_W = 2;
} // namespace cbb_sc::cbb_busmux

static_assert(
    cbb_sc::cbb_busmux::NUM == 3,
    "cbb_busmux: unsupported NUM; this companion is a fixed specialization");
static_assert(
    cbb_sc::cbb_busmux::PLD_W == 2,
    "cbb_busmux: unsupported PLD_W; this companion is a fixed specialization");
