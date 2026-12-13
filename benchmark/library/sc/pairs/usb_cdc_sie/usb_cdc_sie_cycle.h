// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_sie` (RTL module sie).
//
// RTL:      benchmark/library/rtl/usb_cdc_sie.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// The SIE is a composition: it instantiates phy_rx and phy_tx, so M_P
// instantiates the two verified cycle-accurate companions from the sibling
// pairs (../usb_cdc_phy_rx, ../usb_cdc_phy_tx) plus the SIE's own FSM.
//
// CROSS-MODULE TIMING. Every wire that crosses a module boundary carries the
// value the RTL would have seen at the sampling edge, i.e. the PRE-edge value.
// The pair gets that without relying on SC_METHOD scheduling order by capturing
// every cross-module signal on the clk negedge (mid-cycle), when all posedge
// updates of the current cycle have already landed:
//
//   negedge : capture() copies the phy_rx/phy_tx outputs into *_cap and the
//             SIE's combinational tx_valid/tx_data into *_cap, and derives
//             rx_en = ~tx_en & usb_en_i from the captured tx_en
//   posedge : the SIE commits its registers from the captures, the two PHYs
//             sample their captured inputs
//
// The SIE reset is `rstn = rstn_i & ~bus_reset`, where bus_reset is phy_rx's
// registered output. It is reproduced as a real combinational wire so that the
// RTL's asynchronous-reset behaviour is kept exactly: bus_reset rising resets
// the SIE in the same time step, while its falling edge releases the SIE one
// edge later (the wire is still low at that edge).
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "../usb_cdc_phy_rx/usb_cdc_phy_rx_cycle.h"
#include "../usb_cdc_phy_tx/usb_cdc_phy_tx_cycle.h"
#include "usb_cdc_sie_params.h"

namespace cbb_sc {
namespace usb_cdc_sie {

enum PhyState : std::uint8_t {
  kPhyIdle = 0,
  kPhyRxPid = 1,
  kPhyRxAddr = 2,
  kPhyRxEndp = 3,
  kPhyRxData0 = 4,
  kPhyRxData = 5,
  kPhyRxWaitEop = 6,
  kPhyTxHandshakePid = 7,
  kPhyTxDataPid = 8,
  kPhyTxData = 9,
  kPhyTxCrc16_0 = 10,
  kPhyTxCrc16_1 = 11
};

class SieCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn_i{"rstn_i"};
  sc_core::sc_in<bool> clk_gate_i{"clk_gate_i"};

  sc_core::sc_out<std::uint64_t> frame_o{"frame_o"};
  sc_core::sc_out<bool> bus_reset_o{"bus_reset_o"};
  sc_core::sc_out<std::uint64_t> endp_o{"endp_o"};
  sc_core::sc_in<bool> stall_i{"stall_i"};

  sc_core::sc_out<std::uint64_t> out_data_o{"out_data_o"};
  sc_core::sc_out<bool> out_valid_o{"out_valid_o"};
  sc_core::sc_out<bool> out_err_o{"out_err_o"};
  sc_core::sc_out<bool> setup_o{"setup_o"};
  sc_core::sc_out<bool> out_ready_o{"out_ready_o"};
  sc_core::sc_in<bool> out_nak_i{"out_nak_i"};

  sc_core::sc_out<bool> in_req_o{"in_req_o"};
  sc_core::sc_out<bool> in_ready_o{"in_ready_o"};
  sc_core::sc_out<bool> in_data_ack_o{"in_data_ack_o"};
  sc_core::sc_in<bool> in_valid_i{"in_valid_i"};
  sc_core::sc_in<std::uint64_t> in_data_i{"in_data_i"};
  sc_core::sc_in<bool> in_zlp_i{"in_zlp_i"};
  sc_core::sc_in<bool> in_nak_i{"in_nak_i"};

  sc_core::sc_in<bool> usb_en_i{"usb_en_i"};
  sc_core::sc_in<bool> usb_detach_i{"usb_detach_i"};
  sc_core::sc_in<std::uint64_t> addr_i{"addr_i"};
  sc_core::sc_in<std::uint64_t> in_bulk_endps_i{"in_bulk_endps_i"};
  sc_core::sc_in<std::uint64_t> out_bulk_endps_i{"out_bulk_endps_i"};
  sc_core::sc_in<std::uint64_t> in_int_endps_i{"in_int_endps_i"};
  sc_core::sc_in<std::uint64_t> out_int_endps_i{"out_int_endps_i"};
  sc_core::sc_in<std::uint64_t> in_iso_endps_i{"in_iso_endps_i"};
  sc_core::sc_in<std::uint64_t> out_iso_endps_i{"out_iso_endps_i"};
  sc_core::sc_in<std::uint64_t> in_toggle_reset_i{"in_toggle_reset_i"};
  sc_core::sc_in<std::uint64_t> out_toggle_reset_i{"out_toggle_reset_i"};

  sc_core::sc_out<bool> dp_pu_o{"dp_pu_o"};
  sc_core::sc_out<bool> tx_en_o{"tx_en_o"};
  sc_core::sc_out<bool> dp_tx_o{"dp_tx_o"};
  sc_core::sc_out<bool> dn_tx_o{"dn_tx_o"};
  sc_core::sc_in<bool> dp_rx_i{"dp_rx_i"};
  sc_core::sc_in<bool> dn_rx_i{"dn_rx_i"};

  SC_HAS_PROCESS(SieCycle);
  explicit SieCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name), u_phy_rx("u_phy_rx"), u_phy_tx("u_phy_tx") {
    // phy_rx: reset by rstn_i, enable derived from the (captured) tx_en.
    u_phy_rx.clk(clk);
    u_phy_rx.rstn(rstn_i);
    u_phy_rx.clk_gate(clk_gate_i);
    u_phy_rx.rx_en(rx_en_sig);
    u_phy_rx.usb_detach(usb_detach_i);
    u_phy_rx.dp_rx(dp_rx_i);
    u_phy_rx.dn_rx(dn_rx_i);
    u_phy_rx.rx_data(prx_rx_data);
    u_phy_rx.rx_valid(prx_rx_valid);
    u_phy_rx.rx_err(prx_rx_err);
    u_phy_rx.bus_reset(prx_bus_reset);
    u_phy_rx.rx_ready(prx_rx_ready);
    u_phy_rx.dp_pu(prx_dp_pu);

    // phy_tx: reset by the derived rstn, inputs from the SIE's comb outputs.
    u_phy_tx.clk(clk);
    u_phy_tx.rstn(rstn_sig);
    u_phy_tx.clk_gate(clk_gate_i);
    u_phy_tx.tx_valid(tx_valid_live);
    u_phy_tx.tx_data(tx_data_live);
    u_phy_tx.tx_en(ptx_tx_en);
    u_phy_tx.dp_tx(ptx_dp_tx);
    u_phy_tx.dn_tx(ptx_dn_tx);
    u_phy_tx.tx_ready(ptx_tx_ready);

    SC_METHOD(derive_rstn);
    sensitive << rstn_i << prx_bus_reset;
    rstn_sig.write(false);

    SC_METHOD(capture);
    sensitive << clk.neg();

    // The PHY outputs are wired straight through, like real wires: a dedicated
    // method (rather than a read inside eval()) so the SIE's ports always show
    // the PHYs' current values in the same delta, independent of SC_METHOD
    // scheduling order.
    SC_METHOD(pass_phy_outputs);
    sensitive << prx_dp_pu << prx_bus_reset << ptx_tx_en << ptx_dp_tx << ptx_dn_tx;

    SC_METHOD(eval);
    sensitive << clk.pos() << rstn_sig.negedge_event() << prx_rx_valid << prx_rx_err
              << prx_rx_data << prx_rx_ready << ptx_tx_ready;

    // The single driver re-evaluates its combinational outputs whenever a PHY
    // output changes, mirroring the RTL's comb block sensitivity list; the
    // register commit is timestamp-guarded so a re-run at the same edge does
    // not commit twice.
  }

 private:
  // ---- small helpers mirroring the RTL's functions ----
  static std::uint64_t bit(std::uint64_t v, int i) { return (v >> i) & 1u; }
  static std::uint64_t set_bit(std::uint64_t v, int i, bool b) {
    return b ? (v | (std::uint64_t{1} << i)) : (v & ~(std::uint64_t{1} << i));
  }

  // function [4:0] crc5(input [10:0] data)
  static std::uint64_t crc5(std::uint64_t data) {
    std::uint64_t crc = 0x1F;
    for (int i = 0; i <= 10; ++i) {
      if ((bit(data, i) ^ bit(crc, 4)) == 1) {
        crc = ((crc << 1) & 0x1F) ^ 0x05;
      } else {
        crc = (crc << 1) & 0x1F;
      }
    }
    return crc & 0x1F;
  }

  // function [4:0] rev5(input [4:0] data)
  static std::uint64_t rev5(std::uint64_t data) { return reverse_bits(data, 5); }

  // function [15:0] crc16(input [7:0] data, input [15:0] crc)
  static std::uint64_t crc16(std::uint64_t data, std::uint64_t crc_in) {
    std::uint64_t crc = crc_in;
    for (int i = 0; i <= 7; ++i) {
      if ((bit(data, i) ^ bit(crc, 15)) == 1) {
        crc = ((crc << 1) & 0xFFFF) ^ 0x8005;
      } else {
        crc = (crc << 1) & 0xFFFF;
      }
    }
    return crc;
  }

  // function [7:0] rev8(input [7:0] data)
  static std::uint64_t rev8(std::uint64_t data) { return reverse_bits(data, 8); }

  void derive_rstn() { rstn_sig.write(rstn_i.read() && !prx_bus_reset.read()); }

  void pass_phy_outputs() {
    dp_pu_o.write(prx_dp_pu.read());
    bus_reset_o.write(prx_bus_reset.read());
    tx_en_o.write(ptx_tx_en.read());
    dp_tx_o.write(ptx_dp_tx.read());
    dn_tx_o.write(ptx_dn_tx.read());
  }

  // Mid-cycle capture: every cross-module wire, plus the SIE's combinational
  // tx_valid/tx_data (which the PHYs sample at the next posedge).
  void capture() {

    const bool tx_en = ptx_tx_en.read();
    rx_en_sig.write(!tx_en && usb_en_i.read());
    cap_rx_data.write(prx_rx_data.read() & 0xFFu);
    cap_rx_valid.write(prx_rx_valid.read());
    cap_rx_err.write(prx_rx_err.read());
    cap_rx_ready.write(prx_rx_ready.read());
    cap_tx_ready.write(ptx_tx_ready.read());
  }

  // ------------------------------------------------------------------
  // SIE state
  // ------------------------------------------------------------------
  void reset_regs() {
    phy_state_q_ = kPhyIdle;
    pid_q_ = Params::kPidReserved;
    addr_q_ = 0;
    endp_q_ = 0;
    frame_q_ = 0;
    data_q_ = 0;
    crc16_q_ = 0;
    in_toggle_q_ = 0;
    out_toggle_q_ = 0;
    in_zlp_q_ = 0;
    in_byte_q_ = 0;
    delay_cnt_q_ = 0;
    out_err_q_ = false;
    out_eop_q_ = false;
    in_req_q_ = false;
    in_data_ack_q_ = false;
  }

  // The RTL's combinational `always @(/*AS*/...)` block.
  void compute_comb(bool live) {
    const std::uint64_t addr_i_v = addr_i.read() & 0x7F;
    const std::uint64_t in_bulk = in_bulk_endps_i.read() & 0xFFFF;
    const std::uint64_t out_bulk = out_bulk_endps_i.read() & 0xFFFF;
    const std::uint64_t in_int = in_int_endps_i.read() & 0xFFFF;
    const std::uint64_t out_int = out_int_endps_i.read() & 0xFFFF;
    const std::uint64_t in_iso = in_iso_endps_i.read() & 0xFFFF;
    const std::uint64_t out_iso = out_iso_endps_i.read() & 0xFFFF;
    const std::uint64_t in_data_i_v = in_data_i.read() & 0xFF;
    // `live` selects the PHY's CURRENT outputs (post-edge, for the output
    // evaluation the RTL's comb block performs after a gated edge) instead of
    // the pre-edge captures the register commit must use.
    const bool rx_valid = (live ? prx_rx_valid : cap_rx_valid).read();
    const bool rx_err = (live ? prx_rx_err : cap_rx_err).read();
    const std::uint64_t rx_data = (live ? prx_rx_data : cap_rx_data).read() & 0xFF;

    const std::uint64_t in_toggle_endps = in_bulk | in_int | 0x0001;
    const std::uint64_t out_toggle_endps = out_bulk | out_int | 0x0001;
    const std::uint64_t in_valid_endps = in_bulk | in_int | in_iso | 0x0001;
    const std::uint64_t out_valid_endps = out_bulk | out_int | out_iso | 0x0001;
    (void)out_int;

    phy_state_d_ = phy_state_q_;
    pid_d_ = pid_q_;
    addr_d_ = addr_q_;
    endp_d_ = endp_q_;
    frame_d_ = frame_q_;
    data_d_ = rx_data;  // {8'd0, rx_data}
    crc16_d_ = crc16_q_;
    in_toggle_d_ = in_toggle_q_;
    out_toggle_d_ = out_toggle_q_;
    in_zlp_d_ = in_zlp_q_;
    in_byte_d_ = 0;

    out_valid_ = false;
    out_err_ = false;
    out_eop_ = false;
    in_data_ack_ = false;
    tx_data_ = 0;
    tx_valid_ = false;
    in_ready_ = false;
    in_req_ = false;

    const int ep = static_cast<int>(endp_q_);

    if (rx_err) {
      phy_state_d_ = kPhyIdle;
      out_err_ = true;
      return;
    }

    switch (phy_state_q_) {
      case kPhyRxWaitEop:
        if (!rx_valid) {
          phy_state_d_ = kPhyIdle;
        }
        break;
      case kPhyIdle:
        if (rx_valid) {
          phy_state_d_ = kPhyRxPid;
        }
        break;
      case kPhyRxPid: {
        pid_d_ = Params::kPidReserved;
        const std::uint64_t hi = (data_q_ >> 4) & 0xF;
        const std::uint64_t lo = data_q_ & 0xF;
        if (hi == ((~lo) & 0xF)) {
          pid_d_ = lo;
          switch (lo & 0x3) {
            case 0x1:  // Token
              phy_state_d_ = rx_valid ? kPhyRxAddr : kPhyIdle;
              break;
            case 0x3:  // Data
              if (rx_valid) {
                const std::uint64_t d32 = (data_q_ >> 2) & 0x3;
                if ((d32 == ((Params::kPidData0 >> 2) & 0x3) ||
                     d32 == ((Params::kPidData1 >> 2) & 0x3)) &&
                    (pid_q_ == Params::kPidSetup || pid_q_ == Params::kPidOut) &&
                    addr_q_ == addr_i_v && bit(out_valid_endps, ep) == 1) {
                  phy_state_d_ = kPhyRxData0;
                } else {
                  phy_state_d_ = kPhyRxWaitEop;
                }
              } else {
                phy_state_d_ = kPhyIdle;
              }
              break;
            case 0x2:  // Handshake
              if (!rx_valid) {
                phy_state_d_ = kPhyIdle;
                if (((data_q_ >> 2) & 0x3) == ((Params::kPidAck >> 2) & 0x3) &&
                    addr_q_ == addr_i_v && bit(in_toggle_endps, ep) == 1) {
                  in_toggle_d_ = set_bit(in_toggle_d_, ep, !bit(in_toggle_q_, ep));
                  in_data_ack_ = true;
                }
              } else {
                phy_state_d_ = kPhyRxWaitEop;
              }
              break;
            default:  // Special
              phy_state_d_ = rx_valid ? kPhyRxWaitEop : kPhyIdle;
              break;
          }
        } else if (rx_valid) {
          phy_state_d_ = kPhyRxWaitEop;
        } else {
          phy_state_d_ = kPhyIdle;
        }
        crc16_d_ = 0xFFFF;
        break;
      }
      case kPhyRxAddr:
        phy_state_d_ = rx_valid ? kPhyRxEndp : kPhyIdle;
        data_d_ = (data_d_ & 0xFF) | ((data_q_ & 0xFF) << 8);  // data_d[15:8] = data_q[7:0]
        break;
      case kPhyRxEndp: {
        // to invalid addr_q in case of token error
        addr_d_ = set_bit(addr_d_, 0, bit(addr_i_v, 0) == 0);
        if (!rx_valid) {
          phy_state_d_ = kPhyIdle;
          // The RTL's 11-bit token field is {data_q[2:0], data_q[15:8]}, and the
          // received CRC5 is data_q[7:3].
          // {data_q[2:0], data_q[15:8]}: the high 3 bits of the 11-bit field are
          // the low 3 bits of the second byte.
          const std::uint64_t field11 = ((data_q_ & 0x7) << 8) | ((data_q_ >> 8) & 0xFF);
          if (crc5(field11) == rev5(((~data_q_) >> 3) & 0x1F)) {
            if (pid_q_ == Params::kPidSof) {
              frame_d_ = field11;
            } else {
              addr_d_ = (data_q_ >> 8) & 0x7F;
              endp_d_ = ((data_q_ & 0x7) | (bit(data_q_, 15) << 3)) & 0xF;
              if (((data_q_ >> 8) & 0x7F) == addr_i_v) {
                if (pid_q_ == Params::kPidIn) {
                  phy_state_d_ = kPhyTxDataPid;
                  in_req_ = true;
                } else if (pid_q_ == Params::kPidSetup) {
                  in_toggle_d_ = set_bit(in_toggle_d_, 0, true);
                  out_toggle_d_ = set_bit(out_toggle_d_, 0, false);
                  out_eop_ = true;
                }
              }
            }
          }
        } else {
          phy_state_d_ = kPhyRxWaitEop;
        }
        break;
      }
      case kPhyRxData0:
        phy_state_d_ = rx_valid ? kPhyRxData : kPhyIdle;
        data_d_ = (data_d_ & 0xFF) | ((data_q_ & 0xFF) << 8);  // data_d[15:8] = data_q[7:0]
        crc16_d_ = crc16(data_q_ & 0xFF, crc16_q_);
        break;
      case kPhyRxData: {
        if (rx_valid) {
          out_valid_ = true;
        } else {
          if (crc16(data_q_ & 0xFF, crc16_q_) == 0x800D) {
            if ((bit(out_toggle_q_, ep) == bit(pid_q_, 3) &&
                 bit(out_toggle_endps, ep) == 1) ||
                bit(out_iso, ep) == 1) {
              out_toggle_d_ = set_bit(out_toggle_d_, ep, !bit(out_toggle_q_, ep));
              out_eop_ = true;
            } else {
              out_err_ = true;
            }
            phy_state_d_ = (bit(out_toggle_endps, ep) == 1) ? kPhyTxHandshakePid
                                                           : kPhyIdle;
            if (stall_i.read()) {
              pid_d_ = Params::kPidStall;
            } else if (out_nak_i.read()) {
              out_toggle_d_ = set_bit(out_toggle_d_, ep, bit(out_toggle_q_, ep));
              pid_d_ = Params::kPidNak;
            } else {
              pid_d_ = Params::kPidAck;
            }
          } else {
            out_err_ = true;
            phy_state_d_ = kPhyIdle;
          }
        }
        data_d_ = (data_d_ & 0xFF) | ((data_q_ & 0xFF) << 8);
        crc16_d_ = crc16(data_q_ & 0xFF, crc16_q_);
        break;
      }
      case kPhyTxHandshakePid:
        tx_data_ = (((~pid_q_) & 0xF) << 4) | (pid_q_ & 0xF);
        phy_state_d_ = kPhyIdle;
        tx_valid_ = true;
        break;
      case kPhyTxDataPid: {
        tx_valid_ = true;
        if (bit(in_valid_endps, ep) == 0) {
          tx_valid_ = false;
          phy_state_d_ = kPhyIdle;
        } else if (stall_i.read()) {
          if (bit(in_toggle_endps, ep) == 1) {
            pid_d_ = Params::kPidStall;
            tx_data_ = (((~Params::kPidStall) & 0xF) << 4) | Params::kPidStall;
          } else {
            tx_valid_ = false;
          }
          phy_state_d_ = kPhyIdle;
        } else if (in_nak_i.read() ||
                   (!in_valid_i.read() && bit(in_zlp_q_, ep) == 0)) {
          if (bit(in_toggle_endps, ep) == 1) {
            pid_d_ = Params::kPidNak;
            tx_data_ = (((~Params::kPidNak) & 0xF) << 4) | Params::kPidNak;
          } else {
            tx_valid_ = false;
          }
          phy_state_d_ = kPhyIdle;
        } else {
          if (bit(in_toggle_q_, ep) == 0) {
            pid_d_ = Params::kPidData0;
            tx_data_ = (((~Params::kPidData0) & 0xF) << 4) | Params::kPidData0;
          } else {
            pid_d_ = Params::kPidData1;
            tx_data_ = (((~Params::kPidData1) & 0xF) << 4) | Params::kPidData1;
          }
          if (!in_valid_i.read() || in_zlp_i.read()) {
            phy_state_d_ = kPhyTxCrc16_0;
          } else {
            in_ready_ = true;
            phy_state_d_ = kPhyTxData;
          }
        }
        data_d_ = set_bit(data_d_ & ~std::uint64_t{0xFF}, 0, false);  // data_d[7:0] = in_data_i
        data_d_ = (data_d_ & ~std::uint64_t{0xFF}) | in_data_i_v;
        crc16_d_ = 0xFFFF;
        in_zlp_d_ = set_bit(in_zlp_d_, ep, false);
        break;
      }
      case kPhyTxData: {
        tx_data_ = data_q_ & 0xFF;
        const std::uint64_t pkt =
            (endp_q_ == 0) ? (Params::kInCtrlMaxPacketSize - 1)
                           : (bit(in_bulk, ep) ? Params::kInBulkMaxPacketSize - 1
                                               : (bit(in_int, ep)
                                                      ? Params::kInIntMaxPacketSize - 1
                                                      : Params::kInIsoMaxPacketSize - 1));
        if (in_byte_q_ == (pkt & Params::kInWidthMask)) {
          phy_state_d_ = kPhyTxCrc16_0;
          in_zlp_d_ = set_bit(in_zlp_d_, ep, true);
        } else if (!in_valid_i.read()) {
          phy_state_d_ = kPhyTxCrc16_0;
        } else {
          in_ready_ = true;
        }
        data_d_ = (data_d_ & ~std::uint64_t{0xFF}) | in_data_i_v;
        crc16_d_ = crc16(data_q_ & 0xFF, crc16_q_);
        tx_valid_ = true;
        in_byte_d_ = (in_byte_q_ + 1) & Params::kInWidthMask;
        break;
      }
      case kPhyTxCrc16_0:
        tx_data_ = rev8((~crc16_q_ >> 8) & 0xFF);
        phy_state_d_ = kPhyTxCrc16_1;
        tx_valid_ = true;
        break;
      case kPhyTxCrc16_1:
        tx_data_ = rev8((~crc16_q_) & 0xFF);
        phy_state_d_ = kPhyIdle;
        tx_valid_ = true;
        if (bit(in_iso, ep) == 1) {
          in_data_ack_ = true;
        }
        break;
      default:
        phy_state_d_ = kPhyIdle;
        break;
    }

    // The RTL's tx_valid/tx_data are combinational wires into phy_tx, so the
    // PHY's combinational tx_ready follows the CURRENT value; only the PHY's
    // registered sampling uses the pre-edge capture.
    tx_valid_live.write(tx_valid_);
    tx_data_live.write(tx_data_ & 0xFFu);
  }

  // The RTL's two clocked blocks (both gated by clk_gate_i).
  void update_regs(bool rstn_low) {
    if (rstn_low) {
      reset_regs();
      return;
    }
    if (!clk_gate_i.read()) {
      return;
    }
    const bool rx_ready = cap_rx_ready.read();
    const bool tx_ready = cap_tx_ready.read();
    const std::uint64_t in_bulk = in_bulk_endps_i.read() & 0xFFFF;
    const std::uint64_t out_bulk = out_bulk_endps_i.read() & 0xFFFF;
    const std::uint64_t in_int = in_int_endps_i.read() & 0xFFFF;
    const std::uint64_t out_int = out_int_endps_i.read() & 0xFFFF;
    const std::uint64_t in_toggle_endps = in_bulk | in_int | 0x0001;
    const std::uint64_t out_toggle_endps = out_bulk | out_int | 0x0001;
    const std::uint64_t in_valid_endps =
        in_toggle_endps | (in_iso_endps_i.read() & 0xFFFF);

    // ---- delay / sticky-error block ----
    const bool delay_end = (delay_cnt_q_ == 7);
    const std::uint64_t prev_in_toggle = in_toggle_q_;
    const std::uint64_t prev_out_toggle = out_toggle_q_;
    const std::uint64_t prev_in_zlp = in_zlp_q_;
    const std::uint64_t prev_in_byte = in_byte_q_;

    if (phy_state_q_ == kPhyRxPid || phy_state_q_ == kPhyRxEndp ||
        phy_state_q_ == kPhyRxData) {
      delay_cnt_q_ = 0;
      if (rx_ready) {
        if (phy_state_q_ == kPhyRxData) {
          out_err_q_ = out_err_ || out_err_q_;
        }
        out_eop_q_ = out_eop_ || out_eop_q_;
      }
    } else if (!delay_end) {
      delay_cnt_q_ = (delay_cnt_q_ + 1) & 0x7;
    } else {
      out_err_q_ = false;
      out_eop_q_ = false;
    }

    in_req_q_ = in_req_ && rx_ready;
    in_data_ack_q_ = in_data_ack_ && (rx_ready || tx_ready);

    // ---- main state block ----
    if (rx_ready || tx_ready) {
      phy_state_q_ = phy_state_d_;
      pid_q_ = pid_d_;
      addr_q_ = addr_d_;
      endp_q_ = endp_d_;
      frame_q_ = frame_d_;
      data_q_ = data_d_;
      crc16_q_ = crc16_d_;
      in_toggle_q_ = in_toggle_d_ & in_toggle_endps;
      out_toggle_q_ = out_toggle_d_ & out_toggle_endps;
      in_zlp_q_ = in_zlp_d_ & in_valid_endps;
      in_byte_q_ = in_byte_d_;
    }
    for (int i = 0; i < 16; ++i) {
      if (bit(in_toggle_reset_i.read(), i) && bit(in_toggle_endps, i) &&
          !(i == 0)) {
        in_toggle_q_ = set_bit(in_toggle_q_, i, false);
      }
      if (bit(out_toggle_reset_i.read(), i) && bit(out_toggle_endps, i) &&
          !(i == 0)) {
        out_toggle_q_ = set_bit(out_toggle_q_, i, false);
      }
    }
    (void)prev_in_toggle;
    (void)prev_out_toggle;
    (void)prev_in_zlp;
    (void)prev_in_byte;
  }

  void drive_outputs() {
    // The RTL's out_ready_o/in_ready_o are combinational on the PHYs' CURRENT
    // ready outputs, so they use the live ports (not the pre-edge captures the
    // register commit needs).
    const bool rx_ready = prx_rx_ready.read();
    const bool tx_ready = ptx_tx_ready.read();
    const bool delay_end = (delay_cnt_q_ == 7);
    frame_o.write(frame_q_);
    endp_o.write(endp_q_);
    out_data_o.write((data_q_ >> 8) & 0xFF);
    out_valid_o.write(out_valid_);
    out_err_o.write(out_err_q_);
    setup_o.write(pid_q_ == Params::kPidSetup);
    out_ready_o.write((rx_ready && out_valid_) || (delay_end && (out_err_q_ || out_eop_q_)));
    in_req_o.write(in_req_q_);
    in_ready_o.write((tx_ready && in_ready_) || in_data_ack_q_ || in_req_q_);
    in_data_ack_o.write(in_data_ack_q_);
  }

  void eval() {
    const bool rstn_low = !rstn_sig.read();
    // The RTL's next-state block is combinational and its sensitivity list holds
    // every register, so it re-evaluates AFTER a gated edge: out_valid_o,
    // out_err_o, setup_o, in_ready_o and out_ready_o all reflect the POST-edge
    // registers. Evaluating twice reproduces that.
    compute_comb(false);
    if (rstn_low) {
      // The derived reset is asynchronous, so it must be applied on every
      // trigger (a bus reset can land on the same timestamp as a gated edge).
      reset_regs();
    } else {
      const sc_core::sc_time now = sc_core::sc_time_stamp();
      if (now != last_commit_) {
        update_regs(false);
        last_commit_ = now;
      }
    }
    compute_comb(true);
    drive_outputs();
  }

  // ---- SIE registers ----
  std::uint64_t phy_state_q_ = kPhyIdle;
  std::uint64_t pid_q_ = Params::kPidReserved;
  std::uint64_t addr_q_ = 0;
  std::uint64_t endp_q_ = 0;
  std::uint64_t frame_q_ = 0;
  std::uint64_t data_q_ = 0;
  std::uint64_t crc16_q_ = 0;
  std::uint64_t in_toggle_q_ = 0;
  std::uint64_t out_toggle_q_ = 0;
  std::uint64_t in_zlp_q_ = 0;
  std::uint64_t in_byte_q_ = 0;
  std::uint64_t delay_cnt_q_ = 0;
  sc_core::sc_time last_commit_{sc_core::SC_ZERO_TIME};
  bool out_err_q_ = false;
  bool out_eop_q_ = false;
  bool in_req_q_ = false;
  bool in_data_ack_q_ = false;

  // ---- SIE combinational ----
  std::uint64_t phy_state_d_ = kPhyIdle;
  std::uint64_t pid_d_ = Params::kPidReserved;
  std::uint64_t addr_d_ = 0;
  std::uint64_t endp_d_ = 0;
  std::uint64_t frame_d_ = 0;
  std::uint64_t data_d_ = 0;
  std::uint64_t crc16_d_ = 0;
  std::uint64_t in_toggle_d_ = 0;
  std::uint64_t out_toggle_d_ = 0;
  std::uint64_t in_zlp_d_ = 0;
  std::uint64_t in_byte_d_ = 0;
  bool out_valid_ = false;
  bool out_err_ = false;
  bool out_eop_ = false;
  bool in_data_ack_ = false;
  std::uint64_t tx_data_ = 0;
  bool tx_valid_ = false;
  bool in_ready_ = false;
  bool in_req_ = false;

  // ---- cross-module signals ----
  sc_core::sc_signal<bool> rstn_sig{"rstn_sig"};
  sc_core::sc_signal<bool> rx_en_sig{"rx_en_sig"};
  sc_core::sc_signal<bool> tx_valid_live{"tx_valid_live"};
  sc_core::sc_signal<std::uint64_t> tx_data_live{"tx_data_live"};
  sc_core::sc_signal<std::uint64_t> cap_rx_data{"cap_rx_data"};
  sc_core::sc_signal<bool> cap_rx_valid{"cap_rx_valid"};
  sc_core::sc_signal<bool> cap_rx_err{"cap_rx_err"};
  sc_core::sc_signal<bool> cap_rx_ready{"cap_rx_ready"};
  sc_core::sc_signal<bool> cap_tx_ready{"cap_tx_ready"};
  sc_core::sc_signal<std::uint64_t> prx_rx_data{"prx_rx_data"};
  sc_core::sc_signal<bool> prx_rx_valid{"prx_rx_valid"};
  sc_core::sc_signal<bool> prx_rx_err{"prx_rx_err"};
  sc_core::sc_signal<bool> prx_bus_reset{"prx_bus_reset"};
  sc_core::sc_signal<bool> prx_rx_ready{"prx_rx_ready"};
  sc_core::sc_signal<bool> prx_dp_pu{"prx_dp_pu"};
  sc_core::sc_signal<bool> ptx_tx_en{"ptx_tx_en"};
  sc_core::sc_signal<bool> ptx_dp_tx{"ptx_dp_tx"};
  sc_core::sc_signal<bool> ptx_dn_tx{"ptx_dn_tx"};
  sc_core::sc_signal<bool> ptx_tx_ready{"ptx_tx_ready"};

  usb_cdc_phy_rx::PhyRxCycle u_phy_rx;
  usb_cdc_phy_tx::PhyTxCycle u_phy_tx;
};

}  // namespace usb_cdc_sie
}  // namespace cbb_sc
