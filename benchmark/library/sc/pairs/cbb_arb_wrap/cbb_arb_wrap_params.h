// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_arb_wrap {
constexpr unsigned REQ_NUM = 4;
constexpr unsigned QOS_W = 2;
constexpr unsigned ARB_MODE = 4;
} // namespace cbb_sc::cbb_arb_wrap

static_assert(cbb_sc::cbb_arb_wrap::REQ_NUM == 4,
              "cbb_arb_wrap: unsupported REQ_NUM; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::cbb_arb_wrap::QOS_W == 2,
              "cbb_arb_wrap: unsupported QOS_W; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::cbb_arb_wrap::ARB_MODE == 4,
              "cbb_arb_wrap: unsupported ARB_MODE; this companion is a fixed "
              "specialization");
