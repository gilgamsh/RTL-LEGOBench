// SPDX-License-Identifier: MIT
#pragma once
// Verified fixed-parameter specialization. Changing a value requires adapting
// both models and revalidating.
#include <cstdint>
namespace cbb_sc::fifo_prefetch {
constexpr unsigned DATA_BW = 8;
constexpr unsigned RDPL_NUM = 2;
} // namespace cbb_sc::fifo_prefetch

static_assert(cbb_sc::fifo_prefetch::DATA_BW == 8,
              "fifo_prefetch: unsupported DATA_BW; this companion is a fixed "
              "specialization");
static_assert(cbb_sc::fifo_prefetch::RDPL_NUM == 2,
              "fifo_prefetch: unsupported RDPL_NUM; this companion is a fixed "
              "specialization");
