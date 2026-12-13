// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::meta_dff_wrap {
constexpr unsigned INI = 0;
}

static_assert(
    cbb_sc::meta_dff_wrap::INI == 0,
    "meta_dff_wrap: unsupported INI; this companion is a fixed specialization");
