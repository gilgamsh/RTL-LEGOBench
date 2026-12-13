// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the saturation pair.
// Source of truth: the frozen RTL defaults.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace saturation {

struct Params {
  static constexpr int kInWidth = 8;
  static constexpr int kOutWidth = 6;
};

}  // namespace saturation
}  // namespace cbb_sc
