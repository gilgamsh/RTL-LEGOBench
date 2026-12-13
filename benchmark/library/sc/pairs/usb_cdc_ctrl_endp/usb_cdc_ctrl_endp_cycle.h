// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_ctrl_endp`
// (RTL module ctrl_endp).
//
// RTL:      benchmark/library/rtl/usb_cdc_ctrl_endp.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Bit- and cycle-identical transcription of the RTL. Two reset domains:
//
//   dev_state_qq  : async rstn_i, else (clk_gate_i) -> bus_reset_i ? DEFAULT
//                                                      : (in_ready|out_ready) ? dev_state_dd
//   everything else: async rstn = rstn_i & ~bus_reset_i, else (clk_gate_i and
//                    (in_ready_i|out_ready_i)) -> the next-state block, except
//                    for the three "abort" branches that only move state_q.
//
// addr_qq/dev_state_qq are a 2-deep pipeline fed by the next-state block, so
// update_regs() snapshots the pre-edge registers first (AUTHORING.md pitfall):
// `addr_qq <= addr_dd` where addr_dd was computed from the pre-edge addr_qq.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_ctrl_endp_params.h"

namespace cbb_sc {
namespace usb_cdc_ctrl_endp {

enum : std::uint32_t {
  kStIdle = 0,
  kStStall = 1,
  kStSetup = 2,
  kStInData = 3,
  kStOutData = 4,
  kStPreInStatus = 5,
  kStInStatus = 6,
  kStOutStatus = 7,
};

enum : std::uint32_t {
  kRecDevice = 0,
  kRecInterface = 1,
  kRecEndpoint = 2,
};

enum : std::uint32_t {
  kReqNone = 0,
  kReqClearFeature = 1,
  kReqGetConfiguration = 2,
  kReqGetDescriptor = 3,
  kReqGetDescriptorDevice = 4,
  kReqGetDescriptorConfiguration = 5,
  kReqGetDescriptorString = 6,
  kReqGetInterface = 7,
  kReqGetStatus = 8,
  kReqSetAddress = 9,
  kReqSetConfiguration = 10,
  kReqDummy = 11,
  kReqUnsupported = 12,
};

enum : std::uint32_t {
  kPoweredState = 0,
  kDefaultState = 1,
  kAddressState = 2,
  kConfiguredState = 3,
};

class CtrlEndpCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> clk_gate{"clk_gate"};
  sc_core::sc_in<bool> bus_reset{"bus_reset"};

  sc_core::sc_out<bool> configured_o{"configured_o"};
  sc_core::sc_out<bool> usb_en_o{"usb_en_o"};
  sc_core::sc_out<std::uint32_t> addr_o{"addr_o"};
  sc_core::sc_out<bool> stall_o{"stall_o"};
  sc_core::sc_out<std::uint32_t> in_bulk_endps_o{"in_bulk_endps_o"};
  sc_core::sc_out<std::uint32_t> out_bulk_endps_o{"out_bulk_endps_o"};
  sc_core::sc_out<std::uint32_t> in_int_endps_o{"in_int_endps_o"};
  sc_core::sc_out<std::uint32_t> out_int_endps_o{"out_int_endps_o"};
  sc_core::sc_out<std::uint32_t> out_toggle_reset_o{"out_toggle_reset_o"};
  sc_core::sc_out<std::uint32_t> in_toggle_reset_o{"in_toggle_reset_o"};
  sc_core::sc_out<std::uint32_t> in_data_o{"in_data_o"};
  sc_core::sc_out<bool> in_zlp_o{"in_zlp_o"};
  sc_core::sc_out<bool> in_valid_o{"in_valid_o"};

  sc_core::sc_in<bool> in_req_i{"in_req_i"};
  sc_core::sc_in<bool> in_ready_i{"in_ready_i"};
  sc_core::sc_in<bool> setup_i{"setup_i"};
  sc_core::sc_in<bool> in_data_ack_i{"in_data_ack_i"};
  sc_core::sc_in<std::uint32_t> out_data_i{"out_data_i"};
  sc_core::sc_in<bool> out_valid_i{"out_valid_i"};
  sc_core::sc_in<bool> out_err_i{"out_err_i"};
  sc_core::sc_in<bool> out_ready_i{"out_ready_i"};

  SC_HAS_PROCESS(CtrlEndpCycle);
  explicit CtrlEndpCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(on_edge);
    sensitive << clk.pos() << rstn.neg() << bus_reset.pos();
    // No compute_comb()/drive_outputs() here: reading an input port before
    // elaboration binds it is an error. The first edge drives every output.
    reset_regs();
  }

 private:
  static constexpr std::uint32_t kBcMask =
      static_cast<std::uint32_t>(cbb_sc::mask_of(Params::kBcWidth));

  void reset_regs() {
    state_q_ = kStIdle;
    byte_cnt_q_ = 0;
    max_length_q_ = 0;
    in_dir_q_ = false;
    class_q_ = false;
    rec_q_ = kRecDevice;
    req_q_ = kReqNone;
    string_index_q_ = 0;
    dev_state_q_ = kDefaultState;
    dev_state_qq_ = kPoweredState;
    addr_q_ = 0;
    addr_qq_ = 0;
    in_endp_q_ = false;
    endp_q_ = 0;
  }

  void on_edge() {
    compute_comb();   // pre-edge registers
    update_regs();    // pre-edge values only
    drive_outputs();  // recompute the comb outputs from the post-edge registers
  }

  std::uint32_t out_byte() const { return out_data_i.read() & 0xFFu; }
  bool bit_set(std::uint32_t value, std::uint32_t index) const {
    return ((value >> index) & 1u) != 0;
  }

  // ---------------------------------------------------------------- comb ----
  void compute_comb() {
    const std::uint32_t byte_cnt_q = byte_cnt_q_;
    const std::uint32_t req_q = req_q_;
    const std::uint32_t rec_q = rec_q_;
    const bool in_dir_q = in_dir_q_;
    const bool class_q = class_q_;
    const std::uint32_t dev_state_qq = dev_state_qq_;
    const std::uint32_t string_index_q = string_index_q_;
    // in_toggle_endps/out_toggle_endps come from the module's own localparams;
    // ctrl_endp does not take the endpoint map as an input.
    const std::uint32_t in_toggle_endps = Params::kInToggleEndps;
    const std::uint32_t out_toggle_endps = Params::kOutToggleEndps;
    const std::uint32_t out_data_i = out_byte();
    const bool in_req = in_req_i.read();
    const bool in_data_ack = in_data_ack_i.read();

    // Defaults of the next-state block.
    state_d_ = state_q_;
    byte_cnt_d_ = 0;
    max_length_d_ = max_length_q_;
    in_dir_d_ = in_dir_q_;
    class_d_ = class_q_;
    rec_d_ = rec_q;
    req_d_ = req_q;
    string_index_d_ = string_index_q;
    dev_state_d_ = dev_state_q_;
    dev_state_dd_ = dev_state_qq_;
    addr_d_ = addr_q_;
    addr_dd_ = addr_qq_;
    in_endp_d_ = in_endp_q_;
    endp_d_ = endp_q_;
    in_data_ = 0;
    in_zlp_ = false;
    in_valid_ = false;
    in_toggle_reset_ = 0;
    out_toggle_reset_ = 0;

    switch (state_q_) {
      case kStIdle:
      case kStStall:
        break;

      case kStSetup:
        if (out_valid_i.read()) {
          byte_cnt_d_ = (byte_cnt_q + 1) & kBcMask;
          switch (byte_cnt_q) {
            case 0:  // bmRequestType
              in_dir_d_ = bit_set(out_data_i, 7);
              class_d_ = bit_set(out_data_i, 5);
              rec_d_ = out_data_i & 3u;
              if (bit_set(out_data_i, 6) || ((out_data_i >> 2) & 7u) != 0 ||
                  (out_data_i & 3u) == 3u) {
                req_d_ = kReqUnsupported;
              } else {
                req_d_ = kReqNone;
              }
              break;
            case 1:  // bRequest
              req_d_ = kReqUnsupported;
              if (req_q == kReqNone) {
                if (!class_q) {
                  switch (out_data_i) {
                    case 0x01:  // CLEAR_FEATURE
                      if (!in_dir_q && dev_state_qq != kDefaultState) {
                        req_d_ = kReqClearFeature;
                      }
                      break;
                    case 0x08:  // GET_CONFIGURATION
                      if (in_dir_q && rec_q == kRecDevice &&
                          dev_state_qq != kDefaultState) {
                        req_d_ = kReqGetConfiguration;
                      }
                      break;
                    case 0x06:  // GET_DESCRIPTOR
                      if (in_dir_q && rec_q == kRecDevice) {
                        req_d_ = kReqGetDescriptor;
                      }
                      break;
                    case 0x0A:  // GET_INTERFACE
                      if (in_dir_q && rec_q == kRecInterface &&
                          dev_state_qq == kConfiguredState) {
                        req_d_ = kReqGetInterface;
                      }
                      break;
                    case 0x00:  // GET_STATUS
                      if (in_dir_q && dev_state_qq != kDefaultState) {
                        req_d_ = kReqGetStatus;
                      }
                      break;
                    case 0x05:  // SET_ADDRESS
                      if (!in_dir_q && rec_q == kRecDevice) {
                        req_d_ = kReqSetAddress;
                      }
                      break;
                    case 0x09:  // SET_CONFIGURATION
                      if (!in_dir_q && rec_q == kRecDevice &&
                          dev_state_qq != kDefaultState) {
                        req_d_ = kReqSetConfiguration;
                      }
                      break;
                    default:
                      break;
                  }
                } else if (dev_state_qq == kConfiguredState &&
                           (out_data_i == 0x20 || out_data_i == 0x21 ||
                            out_data_i == 0x22 || out_data_i == 0x23)) {
                  req_d_ = kReqDummy;
                }
              }
              break;
            case 2:  // wValue LSB
              switch (req_q) {
                case kReqClearFeature:
                  if (!(rec_q == kRecEndpoint && out_data_i == 0)) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetDescriptor:
                  if (Params::kChannels > 1 && out_data_i <= Params::kChannels) {
                    string_index_d_ = out_data_i;
                  } else if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetInterface:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetStatus:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqSetAddress:
                  if (!bit_set(out_data_i, 7)) {
                    addr_d_ = out_data_i & 0x7Fu;
                  } else {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqSetConfiguration:
                  if (out_data_i == 0) {
                    dev_state_d_ = kAddressState;
                  } else if (out_data_i == 1) {
                    dev_state_d_ = kConfiguredState;
                  } else {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                default:
                  break;
              }
              break;
            case 3:  // wValue MSB
              switch (req_q) {
                case kReqClearFeature:
                case kReqGetConfiguration:
                case kReqGetInterface:
                case kReqGetStatus:
                case kReqSetAddress:
                case kReqSetConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetDescriptor:
                  if (out_data_i == 1 && string_index_q == 0) {
                    req_d_ = kReqGetDescriptorDevice;
                  } else if (out_data_i == 2 && string_index_q == 0) {
                    req_d_ = kReqGetDescriptorConfiguration;
                  } else if (Params::kChannels > 1 && out_data_i == 3) {
                    req_d_ = kReqGetDescriptorString;
                  } else {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                default:
                  break;
              }
              break;
            case 4: {  // wIndex LSB
              in_endp_d_ = bit_set(out_data_i, 7);
              endp_d_ = out_data_i & 0xFu;
              const bool endp_toggle_valid =
                  (bit_set(out_data_i, 7) &&
                   bit_set(in_toggle_endps, out_data_i & 0xFu)) ||
                  (!bit_set(out_data_i, 7) &&
                   bit_set(out_toggle_endps, out_data_i & 0xFu));
              switch (req_q) {
                case kReqClearFeature:
                  if (!(rec_q == kRecEndpoint && endp_toggle_valid)) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetConfiguration:
                case kReqGetDescriptorDevice:
                case kReqGetDescriptorConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetDescriptorString:
                  break;
                case kReqGetInterface:
                  if (!(out_data_i < 2u * Params::kChannels)) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetStatus:
                  if (!((rec_q == kRecDevice && out_data_i == 0) ||
                        (rec_q == kRecInterface &&
                         out_data_i < 2u * Params::kChannels) ||
                        (rec_q == kRecEndpoint && endp_toggle_valid))) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqSetAddress:
                case kReqSetConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                default:
                  break;
              }
              break;
            }
            case 5:  // wIndex MSB
              switch (req_q) {
                case kReqGetDescriptorString:
                  break;
                case kReqClearFeature:
                case kReqGetConfiguration:
                case kReqGetDescriptorDevice:
                case kReqGetDescriptorConfiguration:
                case kReqGetInterface:
                case kReqGetStatus:
                case kReqSetAddress:
                case kReqSetConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                default:
                  break;
              }
              break;
            case 6:  // wLength LSB
              set_max_length_low_byte(out_data_i);
              switch (req_q) {
                case kReqClearFeature:
                case kReqSetAddress:
                case kReqSetConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetConfiguration:
                case kReqGetInterface:
                  if (out_data_i != 1) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetStatus:
                  if (out_data_i != 2) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetDescriptorDevice:
                case kReqGetDescriptorConfiguration:
                case kReqGetDescriptorString:
                  if (Params::kBcWidth < 8 &&
                      (out_data_i >> (Params::kBcWidth < 7 ? Params::kBcWidth
                                                           : 7)) != 0) {
                    max_length_d_ = kBcMask;
                  }
                  break;
                default:
                  break;
              }
              break;
            case 7:  // wLength MSB
              set_max_length_high_byte(out_data_i);
              switch (req_q) {
                case kReqClearFeature:
                case kReqGetConfiguration:
                case kReqGetInterface:
                case kReqGetStatus:
                case kReqSetAddress:
                case kReqSetConfiguration:
                  if (out_data_i != 0) {
                    req_d_ = kReqUnsupported;
                  }
                  break;
                case kReqGetDescriptorDevice:
                case kReqGetDescriptorConfiguration:
                case kReqGetDescriptorString:
                  if (Params::kBcWidth < 16 &&
                      (out_data_i >> (Params::kBcWidth > 8
                                          ? Params::kBcWidth - 8
                                          : 0)) != 0) {
                    max_length_d_ = kBcMask;
                  }
                  break;
                default:
                  break;
              }
              break;
            default:
              break;
          }
        } else if (byte_cnt_q == 8) {  // Setup Stage EOP
          if (req_q == kReqUnsupported) {
            state_d_ = kStStall;
          } else if (in_dir_q) {
            state_d_ = kStInData;
          } else if (max_length_q_ == 0) {
            state_d_ = kStPreInStatus;
          } else {
            state_d_ = kStOutData;
          }
        } else {
          state_d_ = kStStall;
        }
        break;

      case kStInData: {
        byte_cnt_d_ = byte_cnt_q;
        const bool terminal =
            (byte_cnt_q == max_length_q_) ||
            (byte_cnt_q == 0x12 && req_q == kReqGetDescriptorDevice) ||
            (byte_cnt_q == (Params::kCdl & kBcMask) &&
             req_q == kReqGetDescriptorConfiguration) ||
            (byte_cnt_q == 0x04 && req_q == kReqGetDescriptorString &&
             Params::kChannels > 1 && string_index_q == 0) ||
            (byte_cnt_q == (Params::kSdl & kBcMask) &&
             req_q == kReqGetDescriptorString && Params::kChannels > 1 &&
             string_index_q != 0 && string_index_q <= Params::kChannels);
        if (terminal) {
          if (in_data_ack) {
            state_d_ = kStOutStatus;  // Control Read Status Stage
          } else if (!in_req) {
            state_d_ = kStStall;
          }
        } else {
          if (!in_req && !in_data_ack) {
            byte_cnt_d_ = (byte_cnt_q + 1) & kBcMask;
          }
          switch (req_q) {
            case kReqGetConfiguration:
              if (dev_state_qq == kAddressState) {
                in_data_ = 0;
                in_valid_ = true;
              } else if (dev_state_qq == kConfiguredState) {
                in_data_ = 1;
                in_valid_ = true;
              }
              break;
            case kReqGetDescriptorDevice:
              in_data_ = descr_byte(kDevDescr, byte_cnt_q);
              in_valid_ = true;
              break;
            case kReqGetDescriptorConfiguration:
              in_data_ = descr_byte(kConfDescr, byte_cnt_q);
              in_valid_ = true;
              break;
            case kReqGetDescriptorString:
              if (Params::kChannels > 1) {
                if (string_index_q == 0) {
                  in_data_ = descr_byte(kStringDescr00, byte_cnt_q);
                  in_valid_ = true;
                } else if (string_index_q <= Params::kChannels) {
                  if (byte_cnt_q == Params::kSdl - 2) {
                    in_data_ = static_cast<std::uint32_t>(
                        descr_byte(kStringDescrXX, byte_cnt_q) + string_index_q);
                    in_valid_ = true;
                  } else if (byte_cnt_q <= Params::kSdl - 1) {
                    in_data_ = descr_byte(kStringDescrXX, byte_cnt_q);
                    in_valid_ = true;
                  }
                }
              }
              break;
            case kReqGetInterface:
            case kReqGetStatus:
            default:
              in_data_ = 0;
              in_valid_ = true;
              break;
          }
        }
        break;
      }

      case kStOutData:
        if (in_req) {  // Control Write Status Stage
          state_d_ = kStInStatus;
        }
        break;

      case kStPreInStatus:
        state_d_ = kStInStatus;
        break;

      case kStInStatus:
        byte_cnt_d_ = byte_cnt_q;
        in_zlp_ = true;
        in_valid_ = true;
        state_d_ = kStIdle;  // Status Stage ACK
        switch (req_q) {
          case kReqSetAddress:
            addr_dd_ = addr_q_;
            dev_state_dd_ =
                (addr_q_ == 0) ? kDefaultState : kAddressState;
            break;
          case kReqClearFeature:
            if (in_endp_q_) {
              in_toggle_reset_ |= (1u << endp_q_);
            } else {
              out_toggle_reset_ |= (1u << endp_q_);
            }
            break;
          case kReqSetConfiguration:
            dev_state_dd_ = dev_state_q_;
            in_toggle_reset_ = 0xFFFF;
            out_toggle_reset_ = 0xFFFF;
            break;
          default:
            break;
        }
        break;

      case kStOutStatus:
        if (!in_req && !in_data_ack) {  // Status Stage EOP
          state_d_ = kStIdle;
        }
        break;

      default:
        state_d_ = kStIdle;
        break;
    }
  }

  // max_length_d[min(BC_WIDTH-1,7):0] = out_data_i[min(BC_WIDTH-1,7):0]
  void set_max_length_low_byte(std::uint32_t out_data) {
    const int bits = Params::kBcWidth < 8 ? Params::kBcWidth : 8;
    const std::uint32_t mask =
        static_cast<std::uint32_t>(cbb_sc::mask_of(bits));
    max_length_d_ = ((max_length_d_ & ~mask) | (out_data & mask)) & kBcMask;
  }

  // max_length_d[BC_WIDTH-1:min(8,BC_WIDTH-1)] =
  //     out_data_i[BC_WIDTH-1-min(8,BC_WIDTH-1):0]      (BC_WIDTH > 8 only)
  void set_max_length_high_byte(std::uint32_t out_data) {
    if (Params::kBcWidth <= 8) {
      return;
    }
    const int low = Params::kBcWidth - 1 < 8 ? Params::kBcWidth - 1 : 8;
    const std::uint32_t value_mask =
        static_cast<std::uint32_t>(cbb_sc::mask_of(Params::kBcWidth - low));
    const std::uint32_t field_mask =
        static_cast<std::uint32_t>(cbb_sc::mask_of(Params::kBcWidth)) &
        ~static_cast<std::uint32_t>(cbb_sc::mask_of(low));
    max_length_d_ =
        (max_length_d_ & ~field_mask) |
        ((out_data & value_mask) << low);
  }

  bool stall_condition() const {
    const bool in_ready = in_ready_i.read();
    const bool out_ready = out_ready_i.read();
    const bool in_req = in_req_i.read();
    const bool in_data_ack = in_data_ack_i.read();
    return (in_ready &&
            (state_q_ == kStSetup ||
             (state_q_ == kStOutData && !in_req) ||
             (state_q_ == kStPreInStatus && !in_req) ||
             (state_q_ == kStInStatus && !in_data_ack) ||
             (state_q_ == kStOutStatus && !in_req && !in_data_ack))) ||
           (out_ready &&
            (state_q_ == kStInData || state_q_ == kStPreInStatus ||
             state_q_ == kStInStatus ||
             (state_q_ == kStOutStatus && out_valid_i.read())));
  }

  // -------------------------------------------------------------- seq ------
  void update_regs() {
    const bool rstn_i = rstn.read();
    const bool bus_rst = bus_reset.read();
    const bool gate = clk_gate.read();
    const bool handshake = in_ready_i.read() || out_ready_i.read();

    // Domain 1: dev_state_qq, async rstn_i only.
    if (!rstn_i) {
      dev_state_qq_ = kPoweredState;
    } else if (gate) {
      if (bus_rst) {
        dev_state_qq_ = kDefaultState;
      } else if (handshake) {
        dev_state_qq_ = dev_state_dd_;
      }
    }

    // Domain 2: async rstn = rstn_i & ~bus_rst_i.
    if (!(rstn_i && !bus_rst)) {
      state_q_ = kStIdle;
      byte_cnt_q_ = 0;
      max_length_q_ = 0;
      in_dir_q_ = false;
      class_q_ = false;
      rec_q_ = kRecDevice;
      req_q_ = kReqNone;
      string_index_q_ = 0;
      dev_state_q_ = kDefaultState;
      addr_q_ = 0;
      addr_qq_ = 0;
      in_endp_q_ = false;
      endp_q_ = 0;
    } else if (gate && handshake) {
      byte_cnt_q_ = 0;
      if (out_ready_i.read() && out_err_i.read()) {
        if (state_q_ != kStStall) {
          state_q_ = kStIdle;
        }
      } else if (out_ready_i.read() && setup_i.read()) {
        state_q_ = kStSetup;
      } else if (stall_condition()) {
        state_q_ = kStStall;
      } else {
        state_q_ = state_d_;
        byte_cnt_q_ = byte_cnt_d_;
        max_length_q_ = max_length_d_;
        in_dir_q_ = in_dir_d_;
        class_q_ = class_d_;
        rec_q_ = rec_d_;
        req_q_ = req_d_;
        string_index_q_ =
            Params::kChannels > 1 ? string_index_d_ : 0u;
        dev_state_q_ = dev_state_d_;
        addr_q_ = addr_d_;
        addr_qq_ = addr_dd_;
        in_endp_q_ = in_endp_d_;
        endp_q_ = endp_d_;
      }
    }
  }

  void drive_outputs() {
    compute_comb();
    configured_o.write(dev_state_qq_ == kConfiguredState);
    usb_en_o.write(dev_state_qq_ != kPoweredState);
    addr_o.write(addr_qq_ & 0x7Fu);
    stall_o.write(state_q_ == kStStall);
    in_bulk_endps_o.write(Params::kBulkEndps);
    out_bulk_endps_o.write(Params::kBulkEndps);
    in_int_endps_o.write(Params::kIntEndps);
    out_int_endps_o.write(Params::kOutIntEndps);
    out_toggle_reset_o.write(out_toggle_reset_);
    in_toggle_reset_o.write(in_toggle_reset_);
    in_data_o.write(in_data_ & 0xFFu);
    in_zlp_o.write(in_zlp_);
    in_valid_o.write(in_valid_);
  }

  // Registers.
  std::uint32_t state_q_ = kStIdle;
  std::uint32_t byte_cnt_q_ = 0;
  std::uint32_t max_length_q_ = 0;
  bool in_dir_q_ = false;
  bool class_q_ = false;
  std::uint32_t rec_q_ = kRecDevice;
  std::uint32_t req_q_ = kReqNone;
  std::uint32_t string_index_q_ = 0;
  std::uint32_t dev_state_q_ = kDefaultState;
  std::uint32_t dev_state_qq_ = kPoweredState;
  std::uint32_t addr_q_ = 0;
  std::uint32_t addr_qq_ = 0;
  bool in_endp_q_ = false;
  std::uint32_t endp_q_ = 0;

  // Next-state block outputs.
  std::uint32_t state_d_ = kStIdle;
  std::uint32_t byte_cnt_d_ = 0;
  std::uint32_t max_length_d_ = 0;
  bool in_dir_d_ = false;
  bool class_d_ = false;
  std::uint32_t rec_d_ = kRecDevice;
  std::uint32_t req_d_ = kReqNone;
  std::uint32_t string_index_d_ = 0;
  std::uint32_t dev_state_d_ = kDefaultState;
  std::uint32_t dev_state_dd_ = kPoweredState;
  std::uint32_t addr_d_ = 0;
  std::uint32_t addr_dd_ = 0;
  bool in_endp_d_ = false;
  std::uint32_t endp_d_ = 0;
  std::uint32_t in_data_ = 0;
  bool in_zlp_ = false;
  bool in_valid_ = false;
  std::uint32_t in_toggle_reset_ = 0;
  std::uint32_t out_toggle_reset_ = 0;
};

}  // namespace usb_cdc_ctrl_endp
}  // namespace cbb_sc
