// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::sync_dff {
constexpr unsigned INI = 0;
constexpr unsigned SYNC_NUM = 3;
constexpr unsigned BW = 8;
} // namespace cbb_sc::sync_dff

static_assert(
    cbb_sc::sync_dff::INI == 0,
    "sync_dff: unsupported INI; this companion is a fixed specialization");
static_assert(
    cbb_sc::sync_dff::SYNC_NUM == 3,
    "sync_dff: unsupported SYNC_NUM; this companion is a fixed specialization");
static_assert(
    cbb_sc::sync_dff::BW == 8,
    "sync_dff: unsupported BW; this companion is a fixed specialization");
