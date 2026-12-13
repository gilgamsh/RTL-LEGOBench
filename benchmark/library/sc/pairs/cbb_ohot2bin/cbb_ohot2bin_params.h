// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_ohot2bin {
constexpr unsigned OHOT_W = 4;
}

static_assert(cbb_sc::cbb_ohot2bin::OHOT_W == 4,
              "cbb_ohot2bin: unsupported OHOT_W; this companion is a fixed "
              "specialization");
