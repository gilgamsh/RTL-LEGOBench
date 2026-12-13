// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_gray2bin {
constexpr unsigned BIN_W = 8;
}

static_assert(cbb_sc::cbb_gray2bin::BIN_W == 8,
              "cbb_gray2bin: unsupported BIN_W; this companion is a fixed "
              "specialization");
