// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_temp2bin {
constexpr unsigned TEMP_W = 7;
}

static_assert(cbb_sc::cbb_temp2bin::TEMP_W == 7,
              "cbb_temp2bin: unsupported TEMP_W; this companion is a fixed "
              "specialization");
