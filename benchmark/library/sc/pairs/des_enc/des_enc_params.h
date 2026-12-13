// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the `des_enc` pair.
// Source of truth: benchmark/library/contracts/des_enc.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "des_common.h"

namespace cbb_sc {
namespace des_enc {

struct Params {
  static constexpr int kDataBits = des::kDataBits;
  static constexpr int kKeyBits = des::kKeyBits;
  static constexpr int kRounds = des::kRounds;
  // The contract claims 16; the RTL's `valid_ff[15]` is set 15 edges after the
  // accepting edge. See pair.json -> contract_deviations.
  static constexpr int kPipelineLatency = 15;
};

}  // namespace des_enc
}  // namespace cbb_sc
