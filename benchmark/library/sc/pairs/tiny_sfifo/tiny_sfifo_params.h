// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::tiny_sfifo {
constexpr unsigned DEPTH = 4;
constexpr unsigned DATA_BW = 8;
constexpr unsigned OUT_REG_EN = 1;
} // namespace cbb_sc::tiny_sfifo

static_assert(
    cbb_sc::tiny_sfifo::DEPTH == 4,
    "tiny_sfifo: unsupported DEPTH; this companion is a fixed specialization");
static_assert(cbb_sc::tiny_sfifo::DATA_BW == 8,
              "tiny_sfifo: unsupported DATA_BW; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::tiny_sfifo::OUT_REG_EN == 1,
              "tiny_sfifo: unsupported OUT_REG_EN; this companion is a fixed "
              "specialization");
