// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the packet2emesh pair.
// Source of truth: benchmark/library/rtl/packet2emesh.sv
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace packet2emesh {

template <int AddrWidth>
struct ParamsT {
  static constexpr int kAddrWidth = AddrWidth;
  static constexpr int kPacketWidth = 3 * AddrWidth + 8;
  static constexpr std::uint64_t kAddrMask = mask_of(AddrWidth);
  static constexpr std::uint64_t kPacketMask = mask_of(kPacketWidth);
};

using Params = ParamsT<8>;

}  // namespace packet2emesh
}  // namespace cbb_sc
