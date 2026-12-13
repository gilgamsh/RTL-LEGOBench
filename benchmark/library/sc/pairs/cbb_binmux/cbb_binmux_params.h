// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_binmux {
constexpr unsigned NUM = 3;
constexpr unsigned SEL_W = 3;
constexpr unsigned PLD_W = 2;
} // namespace cbb_sc::cbb_binmux

static_assert(
    cbb_sc::cbb_binmux::NUM == 3,
    "cbb_binmux: unsupported NUM; this companion is a fixed specialization");
static_assert(
    cbb_sc::cbb_binmux::SEL_W == 3,
    "cbb_binmux: unsupported SEL_W; this companion is a fixed specialization");
static_assert(
    cbb_sc::cbb_binmux::PLD_W == 2,
    "cbb_binmux: unsupported PLD_W; this companion is a fixed specialization");
