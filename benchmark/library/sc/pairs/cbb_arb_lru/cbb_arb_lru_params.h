// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_arb_lru {
constexpr unsigned REQ_NUM = 4;
}

static_assert(cbb_sc::cbb_arb_lru::REQ_NUM == 4,
              "cbb_arb_lru: unsupported REQ_NUM; this companion is a fixed "
              "specialization");
