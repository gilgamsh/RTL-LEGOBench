// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::arb_wrr {
constexpr unsigned PORT_NUM = 4;
constexpr unsigned WEIGHT_BW = 2;
} // namespace cbb_sc::arb_wrr

static_assert(
    cbb_sc::arb_wrr::PORT_NUM == 4,
    "arb_wrr: unsupported PORT_NUM; this companion is a fixed specialization");
static_assert(
    cbb_sc::arb_wrr::WEIGHT_BW == 2,
    "arb_wrr: unsupported WEIGHT_BW; this companion is a fixed specialization");
