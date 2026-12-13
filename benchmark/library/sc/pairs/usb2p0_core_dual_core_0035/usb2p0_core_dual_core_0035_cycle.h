// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb2p0_core_dual_core_0035`
// (RTL module `usb_recv`).
//
// RTL:      benchmark/library/rtl/usb2p0_core_dual_core_0035.v
// Contract: benchmark/library/contracts/dual_core_0035.json
//
// Cycle-accurate transcription of usb_recv and the submodules it instantiates
// (multisample3, multisample5, usb_clk_recovery, nrzi_decode, usb_bit_destuff,
// usb_reset_detect, usb_sync_detect, usb_recv_sm, usb_crc5, usb_crc16).
// Reset is ASYNCHRONOUS ACTIVE-LOW on rst_n.
//
// Clock-enable map, straight from the RTL (all registers are on clk_48):
//   * every posedge   : multisample3.r, multisample5.r (no reset in the RTL),
//                       usb_clk_recovery.cntr/prev_i, usb_reset_detect.cntr,
//                       usb_recv_sm.shift_reg (strobe-gated), nrzi_decode.prev_i
//                       (nrzi_strobe-gated), usb_bit_destuff.data
//                       (nrzi_strobe-gated), usb_sync_detect.data
//                       (nrzi_strobe-gated), usb_crc5.r / usb_crc16.r;
//   * short_idle_counter, usb_recv_sm.state/clear_shift/xpid/xdata/xdatastrobe/
//     xcrc5_ok/xcrc16_ok : every posedge (held while rst_n is low).
//
//   Tn.pre  : compute_comb() evaluates the RTL's combinational blocks from the
//             PRE-edge registers
//   Tn.edge : update_regs() commits them (pre-edge values only; register
//             chains snapshot their previous stage first)
//   Tn.post : compute_comb() again, then drive_outputs() publishes the
//             post-edge values -- the RTL's combinational outputs (short_idle,
//             usb_rst, xpacket, xdatastrobe) re-evaluate after the edge.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "usb2p0_core_dual_core_0035_params.h"

namespace cbb_sc {
namespace usb2p0_core_dual_core_0035 {

class UsbRecvCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_n{"rst_n"};
  sc_core::sc_in<bool> rx_j{"rx_j"};
  sc_core::sc_in<bool> rx_se0{"rx_se0"};
  sc_core::sc_out<bool> short_idle{"short_idle"};
  sc_core::sc_out<bool> usb_rst{"usb_rst"};
  sc_core::sc_out<std::uint8_t> xpid{"xpid"};
  sc_core::sc_out<std::uint8_t> xdata{"xdata"};
  sc_core::sc_out<bool> xpacket{"xpacket"};
  sc_core::sc_out<bool> xdatastrobe{"xdatastrobe"};
  sc_core::sc_out<bool> xcrc5_ok{"xcrc5_ok"};
  sc_core::sc_out<bool> xcrc16_ok{"xcrc16_ok"};

  SC_HAS_PROCESS(UsbRecvCycle);
  explicit UsbRecvCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_n.neg();
  }

 private:
  // usb_recv_sm state encoding (2'b00 idle, 2'b10 done, 2'b01 pid, 2'b11 data).
  enum SmState : std::uint8_t { kStIdle = 0, kStPid = 1, kStDone = 2, kStData = 3 };

  void reset_regs() {
    short_idle_cnt_ = 0x7;
    clk_cntr_ = 0;
    clk_prev_ = false;
    rd_cntr_ = 0;
    sd_data_ = 0;
    ds_data_ = 0;
    crc5_r_ = 0x1F;
    crc16_r_ = 0xFFFF;
    sm_state_ = kStIdle;
    sm_clear_ = false;
    sm_shift_ = 0;
    sm_xpid_ = 0;
    sm_xdata_ = 0;
    sm_xdatastrobe_ = false;
    sm_xcrc5_ = false;
    sm_xcrc16_ = false;
    // multisample3.r / multisample5.r / nrzi_decode.prev_i have no reset in the
    // RTL: they keep shifting while rst_n is low, so they are deliberately NOT
    // touched here (see eval()).
  }

  // The RTL's combinational blocks, evaluated from the current registers.
  void compute_comb() {
    j_ = majority(ms3_r_ & 0x7, 3) ? true : false;
    se0_ = majority(ms5_r_ & 0x1F, 5) ? true : false;
    short_idle_ = (short_idle_cnt_ == 0);
    nrzi_strobe_ = (clk_cntr_ == 0);
    d_ = (nrzi_prev_ == j_);  // nrzi_decode: same level means a one
    strobe_ = nrzi_strobe_ && (ds_data_ != 0x3F);
    usb_rst_ = (rd_cntr_ == 0);
    sync_ = (sd_data_ == 0x2A) && !j_ && !se0_;
    xpacket_ = (sm_state_ == kStData);

    // usb_crc5: next = {r[3], r[2], r[1]^fb, r[0], fb}, fb = r[4]^d.
    const bool top5 = ((crc5_r_ >> 4) & 1u) != 0;
    crc5_next_ = static_cast<std::uint8_t>((crc5_r_ << 1) & 0x1E);
    if (top5 != d_) {
      crc5_next_ ^= 0x05;
    }
    crc5_valid_ = (crc5_next_ == 0x0C);

    // usb_crc16 (dump tied low): next = {!r[14], r[13:2], !r[1]^fb, r[0], fb}.
    const bool out16 = ((crc16_r_ >> 15) & 1u) != 0;
    crc16_next_ = static_cast<std::uint16_t>((crc16_r_ << 1) & 0xFFFE);
    if (out16 != d_) {
      crc16_next_ ^= 0x8005;
    }
    crc16_valid_ = (crc16_next_ == 0x800D);

    // usb_recv_sm.next_shift = clear_shift ? {1'b0, 7'b1, din} : {shift_reg, din}.
    const int din = d_ ? 1 : 0;
    next_shift_ = sm_clear_ ? static_cast<int>(0x02 | din)
                            : static_cast<int>(((sm_shift_ << 1) | din) & 0x1FF);
  }

  void update_regs() {
    // Pre-edge snapshots: the RTL commits every register from pre-edge values.
    const bool j = j_;
    const bool se0 = se0_;
    const bool d = d_;
    const bool strobe = strobe_;
    const bool nrzi_strobe = nrzi_strobe_;
    const bool xpacket = xpacket_;
    const bool sync = sync_;
    const bool usb_rst_now = usb_rst_;
    const int next_shift = next_shift_;
    const bool crc5_valid = crc5_valid_;
    const bool crc16_valid = crc16_valid_;
    const std::uint8_t crc5_next = crc5_next_;
    const std::uint16_t crc16_next = crc16_next_;

    // multisample3 / multisample5: plain 3- and 5-deep shift registers.
    ms3_r_ = static_cast<std::uint8_t>(((ms3_r_ << 1) | (rx_j.read() ? 1 : 0)) & 0x7);
    ms5_r_ = static_cast<std::uint8_t>(((ms5_r_ << 1) | (rx_se0.read() ? 1 : 0)) & 0x1F);

    // short_idle_counter: reload 7 unless the bus has been idle J for 7 cycles.
    if (se0 || !j || xpacket) {
      short_idle_cnt_ = 0x7;
    } else if (short_idle_cnt_ != 0) {
      short_idle_cnt_ = static_cast<std::uint8_t>((short_idle_cnt_ - 1) & 0x7);
    }

    // usb_clk_recovery: a line transition reloads the counter with 1.
    if (j == clk_prev_) {
      clk_cntr_ = static_cast<std::uint8_t>((clk_cntr_ - 1) & 0x3);
    } else {
      clk_cntr_ = 1;
    }
    clk_prev_ = j;

    // nrzi_decode.prev_i (no reset in the RTL).
    if (nrzi_strobe) {
      nrzi_prev_ = j;
    }

    // usb_bit_destuff.data.
    if (nrzi_strobe) {
      ds_data_ = static_cast<std::uint8_t>(((ds_data_ << 1) | (d ? 1 : 0)) & 0x7F);
    }

    // usb_reset_detect: 120 continuous SE0 cycles (2.5 us).
    if (se0) {
      if (!usb_rst_now) {
        rd_cntr_ = static_cast<std::uint8_t>((rd_cntr_ - 1) & 0x7F);
      }
    } else {
      rd_cntr_ = 120;
    }

    // usb_sync_detect: 3KJ's followed by 2K's (j || se0 == 7'b0101010 + K).
    if (nrzi_strobe) {
      sd_data_ = static_cast<std::uint8_t>(((sd_data_ << 1) | ((j || se0) ? 1 : 0)) & 0x7F);
    }

    // usb_crc5 / usb_crc16: held in reset unless xpacket (state == ST_DATA).
    if (!xpacket) {
      crc5_r_ = 0x1F;
      crc16_r_ = 0xFFFF;
    } else if (strobe) {
      crc5_r_ = crc5_next;
      crc16_r_ = crc16_next;
    }

    // usb_recv_sm.
    if (strobe) {
      sm_clear_ = false;
      sm_xdatastrobe_ = false;
      switch (sm_state_) {
        case kStIdle:
          if (sync && !se0) {
            sm_state_ = kStPid;
            sm_clear_ = true;
          }
          break;
        case kStPid:
          if (se0) {
            sm_state_ = kStIdle;
          } else if ((next_shift & 0x100) != 0) {
            if (((next_shift >> 4) & 0xF) == ((~next_shift) & 0xF)) {
              sm_clear_ = true;
              // xpid <= {next_shift[4], next_shift[5], next_shift[6], next_shift[7]}
              sm_xpid_ = static_cast<std::uint8_t>(reverse_bits((next_shift >> 4) & 0xF, 4));
              sm_state_ = kStData;
              sm_xcrc5_ = false;
              sm_xcrc16_ = false;
            } else {
              sm_state_ = kStDone;
            }
          }
          break;
        case kStData:
          if (se0) {
            sm_state_ = kStIdle;
          } else if ((next_shift & 0x100) != 0) {
            sm_clear_ = true;
            sm_xdata_ = static_cast<std::uint8_t>(reverse_bits(next_shift & 0xFF, 8));
            sm_xdatastrobe_ = true;
            sm_xcrc5_ = crc5_valid;
            sm_xcrc16_ = crc16_valid;
          }
          break;
        default:  // kStDone: only an SE0 returns to idle
          if (se0) {
            sm_state_ = kStIdle;
          }
          break;
      }
      sm_shift_ = static_cast<std::uint8_t>(next_shift & 0xFF);
    }
  }

  void drive_outputs() {
    short_idle.write(short_idle_);
    usb_rst.write(usb_rst_);
    xpid.write(sm_xpid_);
    xdata.write(sm_xdata_);
    xpacket.write(xpacket_);
    xdatastrobe.write(sm_xdatastrobe_ && strobe_);
    xcrc5_ok.write(sm_xcrc5_);
    xcrc16_ok.write(sm_xcrc16_);
  }

  void eval() {
    if (!rst_n.read()) {
      reset_regs();
      compute_comb();
      // The RTL's reset-free registers keep running while rst_n is low.
      ms3_r_ = static_cast<std::uint8_t>(((ms3_r_ << 1) | (rx_j.read() ? 1 : 0)) & 0x7);
      ms5_r_ = static_cast<std::uint8_t>(((ms5_r_ << 1) | (rx_se0.read() ? 1 : 0)) & 0x1F);
      if (nrzi_strobe_) {
        nrzi_prev_ = j_;
      }
      compute_comb();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    compute_comb();
    drive_outputs();
  }

  static int popcount(unsigned value) {
    int n = 0;
    while (value != 0) {
      n += static_cast<int>(value & 1u);
      value >>= 1;
    }
    return n;
  }

  // multisample3/multisample5 are majority filters of their shift registers.
  static bool majority(unsigned r, int width) { return popcount(r) * 2 > width; }

  // ---- registers --------------------------------------------------------
  std::uint8_t ms3_r_ = 0;
  std::uint8_t ms5_r_ = 0;
  std::uint8_t short_idle_cnt_ = 0x7;
  std::uint8_t clk_cntr_ = 0;
  bool clk_prev_ = false;
  bool nrzi_prev_ = false;
  std::uint8_t ds_data_ = 0;
  std::uint8_t rd_cntr_ = 0;
  std::uint8_t sd_data_ = 0;
  std::uint8_t crc5_r_ = 0x1F;
  std::uint16_t crc16_r_ = 0xFFFF;
  std::uint8_t sm_state_ = kStIdle;
  bool sm_clear_ = false;
  std::uint8_t sm_shift_ = 0;
  std::uint8_t sm_xpid_ = 0;
  std::uint8_t sm_xdata_ = 0;
  bool sm_xdatastrobe_ = false;
  bool sm_xcrc5_ = false;
  bool sm_xcrc16_ = false;

  // ---- combinational ----------------------------------------------------
  bool j_ = true;
  bool se0_ = false;
  bool short_idle_ = false;
  bool nrzi_strobe_ = true;
  bool d_ = true;
  bool strobe_ = false;
  bool usb_rst_ = true;
  bool sync_ = false;
  bool xpacket_ = false;
  std::uint8_t crc5_next_ = 0x1F;
  bool crc5_valid_ = false;
  std::uint16_t crc16_next_ = 0xFFFF;
  bool crc16_valid_ = false;
  int next_shift_ = 0;
};

}  // namespace usb2p0_core_dual_core_0035
}  // namespace cbb_sc
