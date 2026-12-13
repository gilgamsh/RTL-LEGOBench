// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_arb_sp {
constexpr unsigned REQ_NUM = 4;
constexpr unsigned SP_MODE = 0;
} // namespace cbb_sc::cbb_arb_sp

static_assert(cbb_sc::cbb_arb_sp::REQ_NUM == 4,
              "cbb_arb_sp: unsupported REQ_NUM; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::cbb_arb_sp::SP_MODE == 0,
              "cbb_arb_sp: unsupported SP_MODE; this companion is a fixed "
              "specialization");
