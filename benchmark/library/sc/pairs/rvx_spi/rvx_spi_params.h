// SPDX-License-Identifier: MIT
//
// Parameterization shared by both companions of the rvx_spi pair.
// RTL module: rvx_spi (benchmark/library/rtl/rvx_spi.sv).
// There is no frozen contract for the RVX peripheral family; the RTL is the
// contract.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_spi {

struct Params {
  static constexpr int kNumChipSelect = 1;
  static constexpr int kAddressWidth = 5;
  static constexpr std::uint64_t kDataMask = mask_of(32);
  // Register map (byte addresses).
  static constexpr std::uint64_t kRegCpol = 0x00;
  static constexpr std::uint64_t kRegCpha = 0x04;
  static constexpr std::uint64_t kRegChipSelect = 0x08;
  static constexpr std::uint64_t kRegClockConf = 0x0C;
  static constexpr std::uint64_t kRegWdata = 0x10;
  static constexpr std::uint64_t kRegRdata = 0x14;
  static constexpr std::uint64_t kRegBusy = 0x18;
  static constexpr std::uint64_t kUnmappedRead = 0xDEADBEEFu;
  // FSM states (one-hot).
  static constexpr std::uint64_t kSpiReady = 0x1;
  static constexpr std::uint64_t kSpiIdle = 0x2;
  static constexpr std::uint64_t kSpiCpol = 0x4;
  static constexpr std::uint64_t kSpiCpolN = 0x8;

  static bool valid_write(bool write_request, std::uint64_t strobe) {
    return write_request && (strobe & mask_of(4)) == mask_of(4);
  }
};

}  // namespace rvx_spi
}  // namespace cbb_sc
