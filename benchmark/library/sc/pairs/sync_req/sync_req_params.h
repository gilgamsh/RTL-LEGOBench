// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::sync_req {
constexpr unsigned INFO_BW = 8;
constexpr unsigned RESP_BW = 8;
constexpr unsigned INFO_INPUT_HOLD = 1;
constexpr unsigned RESP_INPUT_HOLD = 1;
constexpr unsigned SYNC_NUM_D2S = 2;
constexpr unsigned SYNC_NUM_S2D = 2;
} // namespace cbb_sc::sync_req

static_assert(
    cbb_sc::sync_req::INFO_BW == 8,
    "sync_req: unsupported INFO_BW; this companion is a fixed specialization");
static_assert(
    cbb_sc::sync_req::RESP_BW == 8,
    "sync_req: unsupported RESP_BW; this companion is a fixed specialization");
static_assert(cbb_sc::sync_req::INFO_INPUT_HOLD == 1,
              "sync_req: unsupported INFO_INPUT_HOLD; this companion is a "
              "fixed specialization");
static_assert(cbb_sc::sync_req::RESP_INPUT_HOLD == 1,
              "sync_req: unsupported RESP_INPUT_HOLD; this companion is a "
              "fixed specialization");
static_assert(cbb_sc::sync_req::SYNC_NUM_D2S == 2,
              "sync_req: unsupported SYNC_NUM_D2S; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::sync_req::SYNC_NUM_S2D == 2,
              "sync_req: unsupported SYNC_NUM_S2D; this companion is a fixed "
              "specialization");
