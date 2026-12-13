// SPDX-License-Identifier: MIT
//
// Contract parameterization shared by both companions of the event_storage
// pair. Source of truth: benchmark/library/contracts/event_storing_0001.json
// (NBW_STR=4, NS_EVT=4, NBW_EVT=2, active-low asynchronous reset).
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace event_storage {

struct Params {
  static constexpr int kNbwStr = 4;   // counter width
  static constexpr int kNumEvents = 4;
  static constexpr int kNbwEvt = 2;   // read address width
  static constexpr std::uint64_t kStrMask = mask_of(kNbwStr);
  static constexpr std::uint64_t kSaturation = mask_of(kNbwStr);
};

}  // namespace event_storage
}  // namespace cbb_sc
