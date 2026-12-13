// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the helmholtz_resonator pair.
// Source of truth: contracts/helmholtz_0001.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace helmholtz_resonator {

struct Params {
  static constexpr int kWidth = 16;
  static constexpr int kFracBits = 8;
  static constexpr int kCalTolerance = 10;
};

}  // namespace helmholtz_resonator
}  // namespace cbb_sc
