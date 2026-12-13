// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::sfifo_ctrl {
constexpr unsigned DEPTH = 4;
}

static_assert(
    cbb_sc::sfifo_ctrl::DEPTH == 4,
    "sfifo_ctrl: unsupported DEPTH; this companion is a fixed specialization");
