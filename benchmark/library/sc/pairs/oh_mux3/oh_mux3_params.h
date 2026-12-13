// SPDX-License-Identifier: MIT
// Contract parameterization shared by both companions of the oh_mux3 pair.
// Source of truth: contracts/edma_0008.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace oh_mux3 {

struct Params {
  static constexpr int kDw = 8;
};

}  // namespace oh_mux3
}  // namespace cbb_sc
