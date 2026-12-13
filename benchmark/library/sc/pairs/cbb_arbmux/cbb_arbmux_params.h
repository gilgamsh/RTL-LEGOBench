// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_arbmux {
constexpr unsigned ARB_MODE = 0;
constexpr unsigned REQ_NUM = 4;
constexpr unsigned PLD_W = 2;
constexpr unsigned QOS_W = 2;
} // namespace cbb_sc::cbb_arbmux

static_assert(cbb_sc::cbb_arbmux::ARB_MODE == 0,
              "cbb_arbmux: unsupported ARB_MODE; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::cbb_arbmux::REQ_NUM == 4,
              "cbb_arbmux: unsupported REQ_NUM; this companion is a fixed "
              "specialization");
static_assert(
    cbb_sc::cbb_arbmux::PLD_W == 2,
    "cbb_arbmux: unsupported PLD_W; this companion is a fixed specialization");
static_assert(
    cbb_sc::cbb_arbmux::QOS_W == 2,
    "cbb_arbmux: unsupported QOS_W; this companion is a fixed specialization");
