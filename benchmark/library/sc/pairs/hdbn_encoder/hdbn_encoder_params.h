// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the hdbn_encoder pair.
// Source of truth: contracts/hdbn_codec_0001.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace hdbn_encoder {

struct Params {
  static constexpr int kEncoderType = 3;
  static constexpr int kPulseActiveState = 1;
  static constexpr int kPipeDepth = 6;
  static constexpr int kZeroCountWidth = clog2(kEncoderType + 2);
};

}  // namespace hdbn_encoder
}  // namespace cbb_sc

namespace cbb_sc {
namespace hdbn_encoder {

inline constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

inline constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

}  // namespace hdbn_encoder
}  // namespace cbb_sc
