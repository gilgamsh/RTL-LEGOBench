// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::tiny_afifo {
constexpr unsigned DEPTH = 4;
constexpr unsigned SYNC_NUM_W2R = 2;
constexpr unsigned SYNC_NUM_R2W = 2;
constexpr unsigned DATA_BW = 8;
constexpr unsigned OUT_REG_EN = 1;
} // namespace cbb_sc::tiny_afifo

static_assert(
    cbb_sc::tiny_afifo::DEPTH == 4,
    "tiny_afifo: unsupported DEPTH; this companion is a fixed specialization");
static_assert(cbb_sc::tiny_afifo::SYNC_NUM_W2R == 2,
              "tiny_afifo: unsupported SYNC_NUM_W2R; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::tiny_afifo::SYNC_NUM_R2W == 2,
              "tiny_afifo: unsupported SYNC_NUM_R2W; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::tiny_afifo::DATA_BW == 8,
              "tiny_afifo: unsupported DATA_BW; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::tiny_afifo::OUT_REG_EN == 1,
              "tiny_afifo: unsupported OUT_REG_EN; this companion is a fixed "
              "specialization");
