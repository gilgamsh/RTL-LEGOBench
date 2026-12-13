// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_rs {
constexpr unsigned RS_MODE = 2;
constexpr unsigned PLD_W = 8;
} // namespace cbb_sc::cbb_rs

static_assert(
    cbb_sc::cbb_rs::RS_MODE == 2,
    "cbb_rs: unsupported RS_MODE; this companion is a fixed specialization");
static_assert(
    cbb_sc::cbb_rs::PLD_W == 8,
    "cbb_rs: unsupported PLD_W; this companion is a fixed specialization");
