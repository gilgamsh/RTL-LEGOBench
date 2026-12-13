// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::bin2ohot {
constexpr unsigned BIN_W = 4;
}

static_assert(
    cbb_sc::bin2ohot::BIN_W == 4,
    "bin2ohot: unsupported BIN_W; this companion is a fixed specialization");
