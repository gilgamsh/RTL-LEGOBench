// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the
// usb_cdc_ctrl_endp pair. Source of truth:
// benchmark/library/rtl/usb_cdc_ctrl_endp.v (module ctrl_endp).
//
// The descriptor tables below are a byte-for-byte transcription of the RTL's
// localparams. The RTL builds every descriptor as a packed vector whose
// *first* concatenated field is the MSB, i.e. the LAST descriptor byte, so each
// table is written here in Verilog concat order and reversed once. Byte k of a
// descriptor is what the RTL's `DESCR[{byte_cnt, 3'd0} +: 8]` returns.
//
// CHANNELS is pinned to 2 (the RTL default is 1): only CHANNELS>1 compiles the
// string-descriptor and Interface-Association paths, so a single-channel pin
// would leave REQ_GET_DESCRIPTOR_STRING unreachable.
#pragma once

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace usb_cdc_ctrl_endp {

struct Params {
  static constexpr int kVendorId = 0x1234;
  static constexpr int kProductId = 0xABCD;
  static constexpr int kChannels = 2;
  static constexpr int kCtrlMaxPacketSize = 8;
  static constexpr int kInBulkMaxPacketSize = 8;
  static constexpr int kOutBulkMaxPacketSize = 8;

  // RTL localparams, verbatim.
  static constexpr int kSdl = 0x0A;   // STRING_DESCR_XX length
  static constexpr int kCdl =
      (kChannels > 1) ? (0x3A + 0x08) * kChannels + 0x09 : 0x3A + 0x09;
  static constexpr int kDevDescrLen = 0x12;
  static constexpr int kString00Len = 0x04;
  static constexpr int kIaLen = 0x08;
  static constexpr int kCdcLen = 0x3A;
  // BC_WIDTH = ceil_log2(1 + max(0x12, max(CDL, (CHANNELS>1) ? SDL : 0)))
  static constexpr int kMaxDescrLen =
      kDevDescrLen > kCdl ? kDevDescrLen : kCdl;
  static constexpr int kBcWidth = cbb_sc::clog2(1 + kMaxDescrLen);

  // 2*channel+1 / 2*channel+2, indexed by the 3 LSBs of the channel.
  static constexpr std::uint16_t kBulkEndps = [] {
    std::uint16_t m = 0;
    for (int i = 0; i < kChannels; ++i) {
      m |= static_cast<std::uint16_t>(1u << ((2 * (i & 7)) + 1));
    }
    return m;
  }();
  static constexpr std::uint16_t kIntEndps = [] {
    std::uint16_t m = 0;
    for (int i = 0; i < kChannels; ++i) {
      m |= static_cast<std::uint16_t>(1u << ((2 * (i & 7)) + 2));
    }
    return m;
  }();
  static constexpr std::uint16_t kOutIntEndps = 0;
  static constexpr std::uint16_t kCtrlEndps = 0x0001;
  static constexpr std::uint16_t kInToggleEndps =
      kBulkEndps | kIntEndps | kCtrlEndps;
  static constexpr std::uint16_t kOutToggleEndps =
      kBulkEndps | kOutIntEndps | kCtrlEndps;
};

namespace detail {

template <std::size_t N>
constexpr std::array<std::uint8_t, N> reversed(
    const std::array<std::uint8_t, N>& listed) {
  std::array<std::uint8_t, N> out{};
  for (std::size_t i = 0; i < N; ++i) {
    out[i] = listed[N - 1 - i];
  }
  return out;
}

constexpr std::uint8_t lo8(int v) { return static_cast<std::uint8_t>(v & 0xFF); }
constexpr std::uint8_t hi8(int v) {
  return static_cast<std::uint8_t>((v >> 8) & 0xFF);
}

// master_interface / slave_interface / string_index / bulk_endp / int_endp
constexpr int master_interface(int channel) { return 2 * (channel & 0x7F); }
constexpr int slave_interface(int channel) { return 2 * (channel & 0x7F) + 1; }
constexpr int string_index(int channel) { return (channel & 0xFF) + 1; }
constexpr int bulk_endp(int channel) { return 2 * (channel & 7) + 1; }
constexpr int int_endp(int channel) { return 2 * (channel & 7) + 2; }

// Device Descriptor (Verilog concat order).
constexpr std::array<std::uint8_t, 18> dev_descr_listed() {
  return {0x01,                                             // bNumConfigurations
          0x00,                                             // iSerialNumber
          0x00,                                             // iProduct
          0x00,                                             // iManufacturer
          0x01,                                             // bcdDevice[1]
          0x10,                                             // bcdDevice[0]
          hi8(Params::kProductId),                          // idProduct[1]
          lo8(Params::kProductId),                          // idProduct[0]
          hi8(Params::kVendorId),                           // idVendor[1]
          lo8(Params::kVendorId),                           // idVendor[0]
          lo8(Params::kCtrlMaxPacketSize),                  // bMaxPacketSize0
          static_cast<std::uint8_t>(Params::kChannels > 1 ? 0x01 : 0x00),
          static_cast<std::uint8_t>(Params::kChannels > 1 ? 0x02 : 0x00),
          static_cast<std::uint8_t>(Params::kChannels > 1 ? 0xEF : 0x02),
          0x02,                                             // bcdUSB[1]
          0x00,                                             // bcdUSB[0]
          0x01,                                             // bDescriptorType
          0x12};                                            // bLength
}

// String Descriptor Zero (Verilog concat order).
constexpr std::array<std::uint8_t, 4> string_descr_00_listed() {
  return {0x04, 0x09, 0x03, 0x04};
}

// String Descriptor XX, "CDC0" in UTF-16LE (Verilog concat order).
constexpr std::array<std::uint8_t, 10> string_descr_xx_listed() {
  return {0x00, 0x30, 0x00, 0x43, 0x00, 0x44, 0x00, 0x43, 0x03,
          lo8(Params::kSdl)};
}

// CDC Interfaces Descriptor of one channel (Verilog concat order).
constexpr std::array<std::uint8_t, 58> cdc_descr_listed(int i) {
  return {
      0x00, 0x00, lo8(Params::kInBulkMaxPacketSize), 0x02,
      static_cast<std::uint8_t>(0x80 + bulk_endp(i)), 0x05, 0x07,
      0x00, 0x00, lo8(Params::kOutBulkMaxPacketSize), 0x02,
      static_cast<std::uint8_t>(bulk_endp(i)), 0x05, 0x07,
      0x00, 0x00, 0x00, 0x0A, 0x02, 0x00,
      static_cast<std::uint8_t>(slave_interface(i)), 0x04, 0x09,
      0xFF, 0x00, 0x08, 0x03,
      static_cast<std::uint8_t>(0x80 + int_endp(i)), 0x05, 0x07,
      static_cast<std::uint8_t>(slave_interface(i)),
      static_cast<std::uint8_t>(master_interface(i)), 0x06, 0x24, 0x05,
      0x00, 0x02, 0x24, 0x04,
      0x01, 0x00, 0x01, 0x24, 0x05,
      0x01, 0x10, 0x00, 0x24, 0x05,
      static_cast<std::uint8_t>(Params::kChannels > 1 ? string_index(i) : 0),
      0x01, 0x02, 0x02, 0x01, 0x00,
      static_cast<std::uint8_t>(master_interface(i)), 0x04, 0x09};
}

// Interface Association Descriptor of one channel (Verilog concat order).
constexpr std::array<std::uint8_t, 8> ia_descr_listed(int i) {
  return {0x00,
          0x01,
          0x02,
          0x02,
          0x02,
          static_cast<std::uint8_t>(master_interface(i)),
          0x0B,
          0x08};
}

// Configuration Descriptor header (Verilog concat order).
constexpr std::array<std::uint8_t, 9> conf_descr_header_listed() {
  return {0x32,                                    // bMaxPower (100 mA)
          0x80,                                    // bmAttributes
          0x00,                                    // iConfiguration
          0x01,                                    // bConfigurationValue
          lo8(2 * Params::kChannels),              // bNumInterfaces
          hi8(Params::kCdl),                       // wTotalLength[1]
          lo8(Params::kCdl),                       // wTotalLength[0]
          0x02,                                    // bDescriptorType
          0x09};                                   // bLength
}

}  // namespace detail

// Descriptor tables in descriptor-byte order (index 0 = first byte on the wire).
inline constexpr std::array<std::uint8_t, 18> kDevDescr =
    detail::reversed(detail::dev_descr_listed());

inline constexpr std::array<std::uint8_t, 4> kStringDescr00 =
    detail::reversed(detail::string_descr_00_listed());

inline constexpr std::array<std::uint8_t, 10> kStringDescrXX =
    detail::reversed(detail::string_descr_xx_listed());

// CONF_DESCR = header ++ (IA_descr(i) ++ CDC_descr(i)) for every channel: the
// RTL places {cdc_descr(i), ia_descr(i)} at byte 9 + i*(CDL-9)/CHANNELS, so the
// IA descriptor (the concat's LSB half) comes first on the wire.
inline constexpr std::array<std::uint8_t, Params::kCdl> kConfDescr = [] {
  std::array<std::uint8_t, Params::kCdl> out{};
  const std::array<std::uint8_t, 9> hdr =
      detail::reversed(detail::conf_descr_header_listed());
  std::size_t k = 0;
  for (std::uint8_t b : hdr) {
    out[k++] = b;
  }
  for (int i = 0; i < Params::kChannels; ++i) {
    const std::array<std::uint8_t, 8> ia =
        detail::reversed(detail::ia_descr_listed(i));
    const std::array<std::uint8_t, 58> cdc =
        detail::reversed(detail::cdc_descr_listed(i));
    for (std::uint8_t b : ia) {
      out[k++] = b;
    }
    for (std::uint8_t b : cdc) {
      out[k++] = b;
    }
  }
  return out;
}();

// The RTL indexes descriptor tables with the low ceil_log2(len) bits of
// byte_cnt_q, so out-of-range counters wrap.
template <std::size_t N>
constexpr std::uint8_t descr_byte(const std::array<std::uint8_t, N>& table,
                                  unsigned byte_cnt) {
  const unsigned mask = (1u << cbb_sc::clog2(static_cast<int>(N))) - 1u;
  return table[byte_cnt & mask];
}

}  // namespace usb_cdc_ctrl_endp
}  // namespace cbb_sc
