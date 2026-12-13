// SPDX-License-Identifier: MIT
//
// Parameterization shared by both companions of the rvx_bus pair.
// RTL module: rvx_bus (benchmark/library/rtl/rvx_bus.sv).
// There is no frozen contract for the RVX peripheral family; the RTL is the
// contract.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_bus {

struct Params {
  static constexpr int kNumDevices = 2;
  static constexpr int kAddressWidth = 32;
  static constexpr std::uint64_t kAddressMask = mask_of(kAddressWidth);
  static constexpr std::uint64_t kDataMask = mask_of(32);
  static constexpr std::uint64_t kDeviceStart[2] = {0x1000, 0x2000};
  static constexpr std::uint64_t kDeviceSize[2] = {0x1000, 0x2000};

  // The RTL decodes with ~(region_size - 1); this range form is equivalent for
  // power-of-two region sizes and is used as the independent contract check.
  static bool in_region(int device, std::uint64_t address) {
    const std::uint64_t base = kDeviceStart[device] & kAddressMask;
    const std::uint64_t size = kDeviceSize[device];
    return (address & kAddressMask) >= base &&
           (address & kAddressMask) < base + size;
  }
  static std::uint64_t region_mask(int device) {
    return ~(kDeviceSize[device] - 1) & kAddressMask;
  }
};

}  // namespace rvx_bus
}  // namespace cbb_sc
