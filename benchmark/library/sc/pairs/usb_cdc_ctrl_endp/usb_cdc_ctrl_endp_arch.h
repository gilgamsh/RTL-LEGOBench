// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_ctrl_endp`
// (RTL module ctrl_endp).
//
// RTL:      benchmark/library/rtl/usb_cdc_ctrl_endp.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Architecture-level view: the USB 2.0 control-transfer contract, not the
// RTL's byte-by-byte state machine. `decode()` answers the only question an
// architectural model needs to answer for a scripted SETUP stage (the 8
// bytes of a USB 2.0 SETUP packet, USB2.0 9.3):
//
//   * is the request well formed and supported in the current device state?
//   * if it is an IN transfer, which bytes must the data stage return?
//   * what does the status stage handshake, and what does it commit
//     (SET_ADDRESS -> addr_o, SET_CONFIGURATION -> configured_o/dev_state_qq,
//      CLEAR_FEATURE -> the data-toggle reset pulse)?
//
// The device-state model is powered -> default -> address -> configured, with
// `bus_reset_i` returning to default and `rstn_i` to powered. The supported
// request set and its state guards are the frozen contract's; where the RTL
// and the USB spec disagree, pair.json records the deviation.
#pragma once

#include <systemc>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_ctrl_endp_params.h"

namespace cbb_sc {
namespace usb_cdc_ctrl_endp {

enum class DevState : int {
  kPowered = 0,
  kDefault = 1,
  kAddress = 2,
  kConfigured = 3,
};

enum class Response : int {
  kStall = 0,        // ST_STALL: the pipe is stalled until the next SETUP
  kInData = 1,       // IN data stage followed by an OUT status stage
  kNoDataStatus = 2, // no data stage: IN ZLP status stage
  kOutData = 3,      // OUT data stage followed by an IN ZLP status stage
};

struct SetupRequest {
  std::uint8_t bmRequestType = 0;
  std::uint8_t bRequest = 0;
  std::uint8_t wValueL = 0;
  std::uint8_t wValueH = 0;
  std::uint8_t wIndexL = 0;
  std::uint8_t wIndexH = 0;
  std::uint8_t wLengthL = 0;
  std::uint8_t wLengthH = 0;

  int wValue() const { return wValueL | (wValueH << 8); }
  int wIndex() const { return wIndexL | (wIndexH << 8); }
  int wLength() const { return wLengthL | (wLengthH << 8); }
  bool in_dir() const { return (bmRequestType & 0x80u) != 0; }
  bool is_class() const { return (bmRequestType & 0x20u) != 0; }
  int recipient() const { return bmRequestType & 0x03u; }
};

struct TransferPlan {
  Response response = Response::kStall;
  std::vector<std::uint8_t> data;  // IN data-stage bytes, in order
  int addr_after = -1;             // -1 = addr_o unchanged
  int state_after = -1;            // DevState, -1 = unchanged
  bool toggle_all = false;         // SET_CONFIGURATION resets every toggle
  int toggle_endp = -1;            // CLEAR_FEATURE endpoint index
  bool toggle_in = false;          // CLEAR_FEATURE direction (wIndex bit 7)
};

// The RTL saturates the requested length into BC_WIDTH bits:
//   byte 6: max_length[min(BC_WIDTH-1,7):0] = wLength[7:0]
//   byte 7: max_length = {BC_WIDTH{1'b1}} if the remaining bits are non-zero
inline int saturating_length(int wlength) {
  const int bits = Params::kBcWidth;
  const int low = bits < 8 ? bits : 8;
  int value = wlength & static_cast<int>(cbb_sc::mask_of(low));
  if (bits < 8) {
    if (((wlength & 0xFF) >> (bits < 7 ? bits : 7)) != 0) {
      value = static_cast<int>(cbb_sc::mask_of(bits));
    }
    if (((wlength >> (bits > 8 ? bits - 8 : 0)) & 0xFF) != 0) {
      value = static_cast<int>(cbb_sc::mask_of(bits));
    }
  } else if (bits == 8) {
    if ((wlength >> 8) != 0) {
      value = 0xFF;
    }
  }
  return value;
}

class CtrlEndpContractView {
 public:
  int state() const { return static_cast<int>(state_); }
  int addr() const { return addr_; }
  bool configured() const { return state_ == DevState::kConfigured; }

  void reset() {
    state_ = DevState::kPowered;
    addr_ = 0;
  }

  // bus_reset_i: the device returns to DEFAULT_STATE (RTL: dev_state_qq <=
  // DEFAULT_STATE while everything else is held in reset).
  void bus_reset() { state_ = DevState::kDefault; }

  void apply(const TransferPlan& plan) {
    if (plan.state_after >= 0) {
      state_ = static_cast<DevState>(plan.state_after);
    }
    if (plan.addr_after >= 0) {
      addr_ = plan.addr_after;
    }
  }

  bool toggle_endpoint_valid(int windex) const {
    const std::uint32_t index = static_cast<std::uint32_t>(windex & 0xF);
    return (windex & 0x80) != 0 ? ((Params::kInToggleEndps >> index) & 1u) != 0
                                : ((Params::kOutToggleEndps >> index) & 1u) != 0;
  }

  TransferPlan decode(const SetupRequest& r) const {
    TransferPlan plan;
    // bmRequestType: bit 6 must be 0, bits [4:2] (type) must be 0, and the
    // recipient must not be the reserved 2'b11.
    if (((r.bmRequestType >> 6) & 1u) != 0 || ((r.bmRequestType >> 2) & 7u) != 0 ||
        r.recipient() == 3) {
      return plan;  // stall
    }

    if (r.is_class()) {
      // Abstract Control Model requests: only in the configured state.
      if (state_ != DevState::kConfigured) {
        return plan;
      }
      if (r.bRequest != 0x20 && r.bRequest != 0x21 && r.bRequest != 0x22 &&
          r.bRequest != 0x23) {
        return plan;
      }
      const int length = saturating_length(r.wLength());
      if (length == 0) {
        plan.response = Response::kNoDataStatus;
      } else if (r.in_dir()) {
        // REQ_DUMMY: the RTL's IN_DATA default arm emits zeros.
        plan.response = Response::kInData;
        plan.data.assign(static_cast<std::size_t>(length), 0);
      } else {
        plan.response = Response::kOutData;
      }
      return plan;
    }

    const int wvalue = r.wValue();
    const int windex = r.wIndex();
    const int length = saturating_length(r.wLength());
    switch (r.bRequest) {
      case 0x00: {  // GET_STATUS
        if (!r.in_dir() || state_ == DevState::kDefault) return plan;
        if (r.recipient() == 0) {
          if (windex != 0) return plan;
        } else if (r.recipient() == 1) {
          if (windex >= 2 * Params::kChannels) return plan;
        } else if (r.recipient() == 2) {
          if (!toggle_endpoint_valid(windex)) return plan;
        } else {
          return plan;
        }
        if (length != 2) return plan;
        plan.response = Response::kInData;
        plan.data.assign(2, 0);
        return plan;
      }
      case 0x01: {  // CLEAR_FEATURE (ENDPOINT_HALT only)
        if (r.in_dir() || state_ == DevState::kDefault) return plan;
        if (r.recipient() != 2) return plan;
        if (wvalue != 0) return plan;
        if (!toggle_endpoint_valid(windex)) return plan;
        if (length != 0) return plan;
        plan.response = Response::kNoDataStatus;
        plan.toggle_endp = windex & 0xF;
        plan.toggle_in = (windex & 0x80) != 0;
        return plan;
      }
      case 0x05: {  // SET_ADDRESS
        if (r.in_dir() || r.recipient() != 0) return plan;
        if (wvalue > 0x7F) return plan;
        if (length != 0) return plan;
        plan.response = Response::kNoDataStatus;
        plan.addr_after = wvalue;
        plan.state_after = wvalue == 0 ? static_cast<int>(DevState::kDefault)
                                       : static_cast<int>(DevState::kAddress);
        return plan;
      }
      case 0x06: {  // GET_DESCRIPTOR
        if (!r.in_dir() || r.recipient() != 0) return plan;
        const std::vector<std::uint8_t>* descr = nullptr;
        std::vector<std::uint8_t> scratch;
        switch (r.wValueH) {
          case 1:  // DEVICE
            if (r.wValueL != 0 || windex != 0) return plan;
            descr = &kDevDescrVector();
            break;
          case 2:  // CONFIGURATION
            if (r.wValueL != 0 || windex != 0) return plan;
            descr = &kConfDescrVector();
            break;
          case 3:  // STRING
            if (Params::kChannels <= 1 || r.wValueL > Params::kChannels) {
              return plan;
            }
            if (r.wValueL == 0) {
              descr = &kString00Vector();
            } else {
              scratch.assign(kStringDescrXX.begin(), kStringDescrXX.end());
              scratch[8] = static_cast<std::uint8_t>(
                  scratch[8] + r.wValueL);  // the RTL adds string_index_q
              descr = &scratch;
            }
            break;
          default:
            return plan;
        }
        const int terminal = static_cast<int>(descr->size());
        const int count = std::min(length, terminal);
        if (count == 0) {
          plan.response = Response::kNoDataStatus;
          return plan;
        }
        plan.response = Response::kInData;
        plan.data.assign(descr->begin(), descr->begin() + count);
        return plan;
      }
      case 0x08:  // GET_CONFIGURATION
        if (!r.in_dir() || r.recipient() != 0 ||
            state_ == DevState::kDefault) {
          return plan;
        }
        if (wvalue != 0 || windex != 0 || length != 1) return plan;
        plan.response = Response::kInData;
        plan.data.assign(1, state_ == DevState::kAddress ? 0 : 1);
        return plan;
      case 0x09:  // SET_CONFIGURATION
        if (r.in_dir() || r.recipient() != 0 ||
            state_ == DevState::kDefault) {
          return plan;
        }
        if (wvalue > 1 || windex != 0 || length != 0) return plan;
        plan.response = Response::kNoDataStatus;
        plan.state_after = wvalue == 1 ? static_cast<int>(DevState::kConfigured)
                                       : static_cast<int>(DevState::kAddress);
        plan.toggle_all = true;
        return plan;
      case 0x0A:  // GET_INTERFACE
        if (!r.in_dir() || r.recipient() != 1 ||
            state_ != DevState::kConfigured) {
          return plan;
        }
        if (wvalue != 0 || windex >= 2 * Params::kChannels || length != 1) {
          return plan;
        }
        plan.response = Response::kInData;
        plan.data.assign(1, 0);
        return plan;
      default:
        return plan;
    }
  }

  // The descriptor tables as std::vector, for the plan's data payload.
  static const std::vector<std::uint8_t>& kDevDescrVector() {
    static const std::vector<std::uint8_t> v(kDevDescr.begin(), kDevDescr.end());
    return v;
  }
  static const std::vector<std::uint8_t>& kConfDescrVector() {
    static const std::vector<std::uint8_t> v(kConfDescr.begin(),
                                             kConfDescr.end());
    return v;
  }
  static const std::vector<std::uint8_t>& kString00Vector() {
    static const std::vector<std::uint8_t> v(kStringDescr00.begin(),
                                             kStringDescr00.end());
    return v;
  }

 private:
  DevState state_ = DevState::kPowered;
  int addr_ = 0;
};

// SC-level handle on the architectural model, mirroring the other usb_cdc
// pairs' arch wrappers: the testbench keeps the model's state here and the
// descriptor tables are reachable without touching the RTL.
class CtrlEndpArch : public sc_core::sc_module {
 public:
  SC_HAS_PROCESS(CtrlEndpArch);
  explicit CtrlEndpArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {}

  CtrlEndpContractView view;
};

}  // namespace usb_cdc_ctrl_endp
}  // namespace cbb_sc
