// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::sync_bus {
constexpr unsigned SYNC_NUM_D2S = 2;
constexpr unsigned SYNC_NUM_S2D = 2;
constexpr unsigned DATA_BW = 8;
} // namespace cbb_sc::sync_bus

static_assert(cbb_sc::sync_bus::SYNC_NUM_D2S == 2,
              "sync_bus: unsupported SYNC_NUM_D2S; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::sync_bus::SYNC_NUM_S2D == 2,
              "sync_bus: unsupported SYNC_NUM_S2D; this companion is a fixed "
              "specialization");
static_assert(
    cbb_sc::sync_bus::DATA_BW == 8,
    "sync_bus: unsupported DATA_BW; this companion is a fixed specialization");
