// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::bid_rw_reg {
constexpr unsigned DW = 8;
constexpr unsigned INI = 90;
} // namespace cbb_sc::bid_rw_reg

static_assert(
    cbb_sc::bid_rw_reg::DW == 8,
    "bid_rw_reg: unsupported DW; this companion is a fixed specialization");
static_assert(
    cbb_sc::bid_rw_reg::INI == 90,
    "bid_rw_reg: unsupported INI; this companion is a fixed specialization");
