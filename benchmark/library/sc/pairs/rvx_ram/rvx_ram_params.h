// SPDX-License-Identifier: MIT
//
// Parameterization shared by both companions of the rvx_ram pair.
// RTL module: rvx_ram (benchmark/library/rtl/rvx_ram.sv).
// There is no frozen contract for the RVX peripheral family; the RTL is the
// contract. MEMORY_INIT_FILE is empty in this pair, so the RAM starts at zero.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_ram {

struct Params {
  static constexpr int kMemorySize = 8192;             // bytes
  static constexpr int kWords = kMemorySize / 4;
  static constexpr int kAddressWidth = 32;
  static constexpr std::uint64_t kAddressMask = mask_of(kAddressWidth);
  static constexpr std::uint64_t kDataMask = mask_of(kAddressWidth);
  static constexpr int kStrobeWidth = 4;

  // The RTL compares the full unsigned address against MEMORY_SIZE.
  static bool invalid_address(std::uint64_t address) {
    return (address & kAddressMask) >=
           static_cast<std::uint64_t>(kMemorySize);
  }
  static std::uint64_t word_index(std::uint64_t address) {
    return ((address & kAddressMask) >> 2) % static_cast<std::uint64_t>(kWords);
  }
};

}  // namespace rvx_ram
}  // namespace cbb_sc
