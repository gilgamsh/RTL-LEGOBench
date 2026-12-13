// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// decoder_data_control_64b66b pair. Source of truth:
// benchmark/library/rtl/decoder_data_control_64b66b.sv
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace decoder_data_control_64b66b {

struct Params {
  static constexpr int kDataWidth = 64;
  static constexpr int kControlWidth = 8;
  static constexpr int kSyncWidth = 2;
  static constexpr int kPayloadWidth = 56;
  static constexpr int kOutWidth = 66;
  static constexpr std::uint64_t kDataMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kControlMask = mask_of(kControlWidth);
  static constexpr std::uint64_t kSyncMask = mask_of(kSyncWidth);
  static constexpr std::uint64_t kPayloadMask = mask_of(kPayloadWidth);
  static constexpr std::uint64_t kDataSync = 0x1u;     // 01
  static constexpr std::uint64_t kControlSync = 0x2u;  // 10
};

// RTL: the always_comb type_field_valid lookup (only under sync header 10).
constexpr bool type_field_valid(std::uint64_t type_field) {
  switch (type_field & 0xFFu) {
    case 0x1Eu:
    case 0x33u:
    case 0x78u:
    case 0x87u:
    case 0x99u:
    case 0xAAu:
    case 0xB4u:
    case 0xCCu:
    case 0xD2u:
    case 0xE1u:
    case 0xFFu:
    case 0x2Du:
    case 0x4Bu:
    case 0x55u:
    case 0x66u:
      return true;
    default:
      return false;
  }
}

// RTL: the decoder_control_out case statement.
constexpr std::uint64_t control_out_for(std::uint64_t sync, std::uint64_t type_field) {
  if ((sync & Params::kSyncMask) != Params::kControlSync) {
    return 0;
  }
  switch (type_field & 0xFFu) {
    case 0x1Eu: return 0xFFu;
    case 0x33u: return 0x1Fu;
    case 0x78u: return 0x01u;
    case 0x87u: return 0xFEu;
    case 0x99u: return 0xFEu;
    case 0xAAu: return 0xFCu;
    case 0xB4u: return 0xF8u;
    case 0xCCu: return 0xF0u;
    case 0xD2u: return 0xE0u;
    case 0xE1u: return 0xC0u;
    case 0xFFu: return 0x80u;
    case 0x2Du: return 0x1Fu;
    case 0x4Bu: return 0xF1u;
    case 0x55u: return 0x11u;
    case 0x66u: return 0x11u;
    default: return 0;
  }
}

// RTL: the decoder_data_out case statement. `sync` is decoder_data_in[65:64],
// `type_field` is [63:56] and `payload` is [55:0].
constexpr std::uint64_t data_out_for(std::uint64_t sync, std::uint64_t type_field,
                                    std::uint64_t payload) {
  const std::uint64_t p = payload & Params::kPayloadMask;
  const std::uint64_t hi24 = (p >> 32) & mask_of(24);
  if ((sync & Params::kSyncMask) == Params::kDataSync) {
    // decoder_data_in[63:0] = {type_field, payload}
    return ((type_field & Params::kControlMask) << 56) | p;
  }
  if ((sync & Params::kSyncMask) != Params::kControlSync) {
    return 0;
  }
  switch (type_field & 0xFFu) {
    case 0x1Eu:
      return (p == 0x3C78F1E3C78F1Eull) ? 0xFEFEFEFEFEFEFEFEull
                                        : 0x0707070707070707ull;
    case 0x33u: return (hi24 << 40) | (0xFBull << 32) | 0x07070707ull;
    case 0x78u: return (p << 8) | 0xFBu;
    case 0x87u: return 0x07070707070707FDull;
    case 0x99u: return 0x070707070707FD00ull | (p & 0xFFu);
    case 0xAAu: return 0x0707070707FD0000ull | (p & 0xFFFFu);
    case 0xB4u: return 0x07070707FD000000ull | (p & 0xFFFFFFu);
    case 0xCCu: return 0x070707FD00000000ull | (p & 0xFFFFFFFFu);
    case 0xD2u: return 0x0707FD0000000000ull | (p & mask_of(40));
    case 0xE1u: return 0x07FD000000000000ull | (p & mask_of(48));
    case 0xFFu: return 0xFD00000000000000ull | p;
    case 0x2Du: return (hi24 << 40) | (0x9Cull << 32) | 0x07070707ull;
    case 0x4Bu:
      return 0x0707070700000000ull | (((p >> 4) & mask_of(24)) << 8) | 0x9Cu;
    case 0x55u:
      return (hi24 << 40) | (0x9Cull << 32) | ((p & mask_of(24)) << 8) | 0x9Cu;
    case 0x66u:
      return (hi24 << 40) | (0xFBull << 32) | ((p & mask_of(24)) << 8) | 0x9Cu;
    default: return 0;
  }
}

// RTL: the decoder_wrong_ctrl_received case statement (only under sync 10).
constexpr bool wrong_ctrl_for(std::uint64_t sync, std::uint64_t type_field,
                              std::uint64_t payload) {
  const std::uint64_t p = payload & Params::kPayloadMask;
  if ((sync & Params::kSyncMask) != Params::kControlSync) {
    return false;
  }
  switch (type_field & 0xFFu) {
    case 0x1Eu: return !(p == 0x3C78F1E3C78F1Eull || p == 0);
    case 0x33u: return (p & mask_of(32)) != 0;
    case 0x87u: return p != 0;
    case 0x99u: return (p >> 8) != 0;
    case 0xAAu: return (p >> 16) != 0;
    case 0xB4u: return (p >> 24) != 0;
    case 0xCCu: return (p >> 32) != 0;
    case 0xD2u: return (p >> 40) != 0;
    case 0xE1u: return (p >> 48) != 0;
    case 0x2Du: return (p & mask_of(32)) != 0xF0000000ull;
    case 0x4Bu: return ((p >> 28) != 0) || ((p & 0xFu) != 0xFu);
    case 0x55u: return ((p >> 24) & 0xFFu) != 0xFFu;
    case 0x66u: return ((p >> 24) & 0xFFu) != 0x0Fu;
    default: return false;
  }
}

}  // namespace decoder_data_control_64b66b
}  // namespace cbb_sc
