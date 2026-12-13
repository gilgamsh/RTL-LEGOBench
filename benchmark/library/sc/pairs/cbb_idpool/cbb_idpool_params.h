// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_idpool {
constexpr unsigned ID_N = 4;
constexpr unsigned ID_W = 2;
} // namespace cbb_sc::cbb_idpool

static_assert(
    cbb_sc::cbb_idpool::ID_N == 4,
    "cbb_idpool: unsupported ID_N; this companion is a fixed specialization");
static_assert(
    cbb_sc::cbb_idpool::ID_W == 2,
    "cbb_idpool: unsupported ID_W; this companion is a fixed specialization");
