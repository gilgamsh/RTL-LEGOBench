// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_cdc_pulse {
constexpr unsigned SYNC_STAGE = 2;
}

static_assert(cbb_sc::cbb_cdc_pulse::SYNC_STAGE == 2,
              "cbb_cdc_pulse: unsupported SYNC_STAGE; this companion is a "
              "fixed specialization");
