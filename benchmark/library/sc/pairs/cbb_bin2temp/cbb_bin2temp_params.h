// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_bin2temp {
constexpr unsigned BIN_W = 3;
}

static_assert(cbb_sc::cbb_bin2temp::BIN_W == 3,
              "cbb_bin2temp: unsupported BIN_W; this companion is a fixed "
              "specialization");
