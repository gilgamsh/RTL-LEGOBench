// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `usb_cdc_bulk_endp` (RTL module bulk_endp).
//
// RTL:      benchmark/library/rtl/usb_cdc_bulk_endp.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// The endpoint is a composition: in_fifo and out_fifo share clk_i, clk_gate_i
// and the derived reset `rstn = rstn_i & ~bus_reset_i`. M_P therefore instantiates
// the two cycle-accurate sub-companions from the sibling pairs and derives the
// reset combinationally, exactly as the RTL's `assign rstn = rstn_i & ~bus_reset_i`
// does. The two sub-FIFOs never interact, so their SC_METHOD order in a delta is
// irrelevant.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "../usb_cdc_in_fifo/usb_cdc_in_fifo_cycle.h"
#include "../usb_cdc_out_fifo/usb_cdc_out_fifo_cycle.h"
#include "usb_cdc_bulk_endp_params.h"

namespace cbb_sc {
namespace usb_cdc_bulk_endp {

class BulkEndpCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rstn{"rstn"};
  sc_core::sc_in<bool> bus_reset{"bus_reset"};
  sc_core::sc_in<bool> clk_gate{"clk_gate"};

  // ---- to/from Application ----
  sc_core::sc_in<std::uint64_t> app_in_data{"app_in_data"};
  sc_core::sc_in<bool> app_in_valid{"app_in_valid"};
  sc_core::sc_out<bool> app_in_ready{"app_in_ready"};
  sc_core::sc_out<std::uint64_t> app_out_data{"app_out_data"};
  sc_core::sc_out<bool> app_out_valid{"app_out_valid"};
  sc_core::sc_in<bool> app_out_ready{"app_out_ready"};

  // ---- to/from SIE, IN ----
  sc_core::sc_out<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> in_valid{"in_valid"};
  sc_core::sc_in<bool> in_req{"in_req"};
  sc_core::sc_in<bool> in_ready{"in_ready"};
  sc_core::sc_in<bool> in_data_ack{"in_data_ack"};

  // ---- to/from SIE, OUT ----
  sc_core::sc_out<bool> out_nak{"out_nak"};
  sc_core::sc_in<std::uint64_t> out_data{"out_data"};
  sc_core::sc_in<bool> out_valid{"out_valid"};
  sc_core::sc_in<bool> out_err{"out_err"};
  sc_core::sc_in<bool> out_ready{"out_ready"};

  SC_HAS_PROCESS(BulkEndpCycle);
  explicit BulkEndpCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name), u_in_fifo("u_in_fifo"), u_out_fifo("u_out_fifo") {
    // The endpoint reset is combinational; it is driven from the (negedge-driven)
    // inputs, so it is settled well before the next posedge.
    SC_METHOD(derive_reset);
    sensitive << rstn << bus_reset;
    rstn_int.write(false);

    u_in_fifo.clk(clk);
    u_in_fifo.rstn(rstn_int);
    u_in_fifo.clk_gate(clk_gate);
    u_in_fifo.app_in_data(app_in_data);
    u_in_fifo.app_in_valid(app_in_valid);
    u_in_fifo.app_in_ready(app_in_ready);
    u_in_fifo.in_req(in_req);
    u_in_fifo.in_ready(in_ready);
    u_in_fifo.in_data_ack(in_data_ack);
    u_in_fifo.in_data(in_data);
    u_in_fifo.in_valid(in_valid);
    u_in_fifo.in_empty(in_empty_unused);
    u_in_fifo.in_full(in_full_unused);

    u_out_fifo.clk(clk);
    u_out_fifo.rstn(rstn_int);
    u_out_fifo.clk_gate(clk_gate);
    u_out_fifo.out_data(out_data);
    u_out_fifo.out_valid(out_valid);
    u_out_fifo.out_err(out_err);
    u_out_fifo.out_ready(out_ready);
    u_out_fifo.out_nak(out_nak);
    u_out_fifo.app_out_ready(app_out_ready);
    u_out_fifo.app_out_data(app_out_data);
    u_out_fifo.app_out_valid(app_out_valid);
    u_out_fifo.out_empty(out_empty_unused);
    u_out_fifo.out_full(out_full_unused);
  }

 private:
  void derive_reset() { rstn_int.write(rstn.read() && !bus_reset.read()); }

  sc_core::sc_signal<bool> rstn_int{"rstn_int"};
  // The endpoint does not export the sub-FIFO status flags.
  sc_core::sc_signal<bool> in_empty_unused{"in_empty_unused"};
  sc_core::sc_signal<bool> in_full_unused{"in_full_unused"};
  sc_core::sc_signal<bool> out_empty_unused{"out_empty_unused"};
  sc_core::sc_signal<bool> out_full_unused{"out_full_unused"};
  usb_cdc_in_fifo::InFifoCycle u_in_fifo;
  usb_cdc_out_fifo::OutFifoCycle u_out_fifo;
};

}  // namespace usb_cdc_bulk_endp
}  // namespace cbb_sc
