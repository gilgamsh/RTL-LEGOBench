// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// encoder_data_64b66b pair. Source of truth:
// benchmark/library/contracts/64b66b_codec.json
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace encoder_data_64b66b {

struct Params {
  static constexpr int kDataWidth = 64;
  static constexpr int kControlWidth = 8;
  static constexpr int kSyncWidth = 2;
  static constexpr int kOutWidth = kSyncWidth + kDataWidth;  // 66
  static constexpr std::uint64_t kDataMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kControlMask = mask_of(kControlWidth);
  static constexpr std::uint64_t kOutMask = mask_of(kOutWidth);
  static constexpr std::uint64_t kDataSync = 0x1u;
  static constexpr std::uint64_t kControlSync = 0x2u;
};

}  // namespace encoder_data_64b66b
}  // namespace cbb_sc
