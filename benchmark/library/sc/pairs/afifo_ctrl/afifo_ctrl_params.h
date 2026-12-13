// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::afifo_ctrl {
constexpr unsigned DEPTH = 4;
constexpr unsigned SYNC_NUM_W2R = 2;
constexpr unsigned SYNC_NUM_R2W = 2;
constexpr unsigned GRAY_ADDR_LPL = 0;
} // namespace cbb_sc::afifo_ctrl

static_assert(
    cbb_sc::afifo_ctrl::DEPTH == 4,
    "afifo_ctrl: unsupported DEPTH; this companion is a fixed specialization");
static_assert(cbb_sc::afifo_ctrl::SYNC_NUM_W2R == 2,
              "afifo_ctrl: unsupported SYNC_NUM_W2R; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::afifo_ctrl::SYNC_NUM_R2W == 2,
              "afifo_ctrl: unsupported SYNC_NUM_R2W; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::afifo_ctrl::GRAY_ADDR_LPL == 0,
              "afifo_ctrl: unsupported GRAY_ADDR_LPL; this companion is a "
              "fixed specialization");
