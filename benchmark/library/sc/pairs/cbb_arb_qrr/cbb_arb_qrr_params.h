// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_arb_qrr {
constexpr unsigned REQ_NUM = 4;
constexpr unsigned QOS_W = 2;
} // namespace cbb_sc::cbb_arb_qrr

static_assert(cbb_sc::cbb_arb_qrr::REQ_NUM == 4,
              "cbb_arb_qrr: unsupported REQ_NUM; this companion is a fixed "
              "specialization");
static_assert(
    cbb_sc::cbb_arb_qrr::QOS_W == 2,
    "cbb_arb_qrr: unsupported QOS_W; this companion is a fixed specialization");
