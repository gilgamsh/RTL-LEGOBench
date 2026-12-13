// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::arb_sp {
constexpr unsigned PORT_NUM = 4;
}

static_assert(
    cbb_sc::arb_sp::PORT_NUM == 4,
    "arb_sp: unsupported PORT_NUM; this companion is a fixed specialization");
