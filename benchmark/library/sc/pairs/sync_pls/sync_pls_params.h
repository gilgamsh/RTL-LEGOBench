// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::sync_pls {
constexpr unsigned SYNC_NUM_D2S = 2;
constexpr unsigned SYNC_NUM_S2D = 2;
constexpr unsigned CNT_BW = 0;
} // namespace cbb_sc::sync_pls

static_assert(cbb_sc::sync_pls::SYNC_NUM_D2S == 2,
              "sync_pls: unsupported SYNC_NUM_D2S; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::sync_pls::SYNC_NUM_S2D == 2,
              "sync_pls: unsupported SYNC_NUM_S2D; this companion is a fixed "
              "specialization");
static_assert(
    cbb_sc::sync_pls::CNT_BW == 0,
    "sync_pls: unsupported CNT_BW; this companion is a fixed specialization");
