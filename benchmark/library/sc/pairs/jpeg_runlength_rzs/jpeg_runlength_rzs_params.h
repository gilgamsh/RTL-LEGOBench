// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the
// jpeg_runlength_rzs pair. Source of truth:
// benchmark/library/contracts/jpeg_runlength_enc_0001.json (synchronous
// active-high reset, coefficient_width 12, block_coefficients 64).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace jpeg_runlength_rzs {

struct Params {
  static constexpr int kCoeffWidth = 12;
  static constexpr int kSymbolWidth = 4;
  static constexpr std::uint64_t kCoeffMask = mask_of(kCoeffWidth);
  static constexpr std::uint64_t kSymbolMask = mask_of(kSymbolWidth);
  // The RTL's ZRL and EOB encodings, kept distinct by this stage.
  static constexpr std::uint64_t kZrlRun = 15;
  static constexpr std::uint64_t kEobRun = 0;
};

}  // namespace jpeg_runlength_rzs
}  // namespace cbb_sc
