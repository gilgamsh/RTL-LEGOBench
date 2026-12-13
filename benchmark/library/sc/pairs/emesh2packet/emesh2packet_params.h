// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the emesh2packet pair.
// Source of truth: benchmark/library/rtl/emesh2packet.sv
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace emesh2packet {

template <int AddrWidth>
struct ParamsT {
  static constexpr int kAddrWidth = AddrWidth;
  static constexpr int kPacketWidth = 3 * AddrWidth + 8;
  static constexpr std::uint64_t kAddrMask = mask_of(AddrWidth);
  static constexpr std::uint64_t kPacketMask = mask_of(kPacketWidth);
};

using Params = ParamsT<8>;

}  // namespace emesh2packet
}  // namespace cbb_sc
