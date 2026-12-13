// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// encoder_control_64b66b pair. Source of truth:
// benchmark/library/rtl/encoder_control_64b66b.sv
//
// The RTL's two lookup tables are transcribed here as constexpr functions so
// that the pair does not duplicate 100 lines of case statements; both
// companions use the same table, exactly as the RTL does.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace encoder_control_64b66b {

struct Params {
  static constexpr int kDataWidth = 64;
  static constexpr int kControlWidth = 8;
  static constexpr int kTypeWidth = 8;
  static constexpr int kWordsWidth = 56;
  static constexpr int kOutWidth = 2 + kTypeWidth + kWordsWidth;  // 66
  static constexpr std::uint64_t kDataMask = mask_of(kDataWidth);
  static constexpr std::uint64_t kControlMask = mask_of(kControlWidth);
  static constexpr std::uint64_t kTypeMask = mask_of(kTypeWidth);
  static constexpr std::uint64_t kWordsMask = mask_of(kWordsWidth);
  static constexpr std::uint64_t kControlSync = 0x2u;
};

// RTL: function [7:0] get_output(input [63:0] data_in, input [7:0] control_input)
constexpr std::uint64_t type_field_for(std::uint64_t data_in, std::uint64_t control) {
  switch (control & 0xFFu) {
    case 0xFFu:
      if (data_in == 0x0707070707070707ull) return 0x1Eu;
      if (data_in == 0xFEFEFEFEFEFEFEFEull) return 0x1Eu;
      if (data_in == 0x07070707070707FDull) return 0x87u;
      return 0u;
    case 0x1Fu:
      if ((data_in & mask_of(40)) == 0xFB07070707ull) return 0x33u;
      if ((data_in & mask_of(40)) == 0x9C07070707ull) return 0x2Du;
      return 0u;
    case 0x01u:
      if ((data_in & mask_of(8)) == 0xFBu) return 0x78u;
      return 0u;
    case 0xFEu:
      if ((data_in >> 8) == 0x070707070707FDull) return 0x99u;
      return 0u;
    case 0xFCu:
      if ((data_in >> 16) == 0x0707070707FDull) return 0xAAu;
      return 0u;
    case 0xF8u:
      if ((data_in >> 24) == 0x07070707FDull) return 0xB4u;
      return 0u;
    case 0xF0u:
      if ((data_in >> 32) == 0x070707FDull) return 0xCCu;
      return 0u;
    case 0xE0u:
      if ((data_in >> 40) == 0x0707FDull) return 0xD2u;
      return 0u;
    case 0xC0u:
      if ((data_in >> 48) == 0x07FDull) return 0xE1u;
      return 0u;
    case 0x80u:
      if ((data_in >> 56) == 0xFDu) return 0xFFu;
      return 0u;
    case 0xF1u:
      if ((((data_in >> 32) << 8) | (data_in & 0xFFu)) == 0x070707079Cull) return 0x4Bu;
      return 0u;
    case 0x11u:
      if (((((data_in >> 32) & 0xFFu) << 8) | (data_in & 0xFFu)) == 0x9C9Cull) return 0x55u;
      if (((((data_in >> 32) & 0xFFu) << 8) | (data_in & 0xFFu)) == 0xFB9Cull) return 0x66u;
      return 0u;
    default:
      return 0u;
  }
}

// RTL: the encoded_ctrl_words case statement inside the registered always block.
constexpr std::uint64_t ctrl_words_for(std::uint64_t data_in, std::uint64_t control) {
  const std::uint64_t hi24 = (data_in >> 40) & mask_of(24);
  switch (control & 0xFFu) {
    case 0xFFu:
      if (data_in == 0x0707070707070707ull) return 0;
      // Eight 7-bit fields of 7'h1E, NOT eight bytes: the RTL concatenates
      // 7'h1E eight times, which packs to 0x3C78F1E3C78F1E.
      if (data_in == 0xFEFEFEFEFEFEFEFEull) return 0x3C78F1E3C78F1Eull;
      if (data_in == 0x07070707070707FDull) return 0;
      return 0;
    case 0x1Fu:
      if ((data_in & mask_of(40)) == 0xFB07070707ull) return hi24 << 32;
      if ((data_in & mask_of(40)) == 0x9C07070707ull) return (hi24 << 32) | (0xFull << 28);
      return 0;
    case 0x01u:
      if ((data_in & mask_of(8)) == 0xFBu) return (data_in >> 8) & mask_of(56);
      return 0;
    case 0xFEu:
      if ((data_in >> 8) == 0x070707070707FDull) return data_in & 0xFFu;
      return 0;
    case 0xFCu:
      if ((data_in >> 16) == 0x0707070707FDull) return data_in & mask_of(16);
      return 0;
    case 0xF8u:
      if ((data_in >> 24) == 0x07070707FDull) return data_in & mask_of(24);
      return 0;
    case 0xF0u:
      if ((data_in >> 32) == 0x070707FDull) return data_in & mask_of(32);
      // NOTE: the RTL writes 56'hFFFFFFF here, unlike every other default.
      return 0xFFFFFFFull;
    case 0xE0u:
      if ((data_in >> 40) == 0x0707FDull) return data_in & mask_of(40);
      return 0;
    case 0xC0u:
      if ((data_in >> 48) == 0x07FDull) return data_in & mask_of(48);
      return 0;
    case 0x80u:
      if ((data_in >> 56) == 0xFDu) return data_in & mask_of(56);
      return 0;
    case 0xF1u:
      if ((((data_in >> 32) << 8) | (data_in & 0xFFu)) == 0x070707079Cull) {
        return (((data_in >> 8) & mask_of(24)) << 4) | 0xFull;
      }
      return 0;
    case 0x11u:
      if (((((data_in >> 32) & 0xFFu) << 8) | (data_in & 0xFFu)) == 0x9C9Cull) {
        return (hi24 << 32) | (0xFFull << 24) | ((data_in >> 8) & mask_of(24));
      }
      if (((((data_in >> 32) & 0xFFu) << 8) | (data_in & 0xFFu)) == 0xFB9Cull) {
        return (hi24 << 32) | (0x0Full << 24) | ((data_in >> 8) & mask_of(24));
      }
      return 0;
    default:
      return 0;
  }
}

}  // namespace encoder_control_64b66b
}  // namespace cbb_sc
