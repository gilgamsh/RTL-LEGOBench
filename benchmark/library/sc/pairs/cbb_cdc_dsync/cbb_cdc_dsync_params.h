// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::cbb_cdc_dsync {
constexpr unsigned SYNC_STAGE = 2;
constexpr unsigned DATA_W = 8;
constexpr unsigned RST_VAL = 0;
} // namespace cbb_sc::cbb_cdc_dsync

static_assert(cbb_sc::cbb_cdc_dsync::SYNC_STAGE == 2,
              "cbb_cdc_dsync: unsupported SYNC_STAGE; this companion is a "
              "fixed specialization");
static_assert(cbb_sc::cbb_cdc_dsync::DATA_W == 8,
              "cbb_cdc_dsync: unsupported DATA_W; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::cbb_cdc_dsync::RST_VAL == 0,
              "cbb_cdc_dsync: unsupported RST_VAL; this companion is a fixed "
              "specialization");
