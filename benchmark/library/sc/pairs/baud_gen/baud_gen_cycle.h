// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `baud_gen`.
//
// RTL:      benchmark/library/rtl/baud_gen.sv
// Contract: benchmark/library/contracts/uart_0001.json
//
// Cycle-accurate companion. The RTL has TWO independent always blocks with two
// independent ASYNCHRONOUS ACTIVE-LOW resets (tx_rst, rx_rst), so each side is
// modelled by its own SC_METHOD. A shared method would let one side advance on
// the other side's reset edge, which the RTL never does.
//
//   Tn.pre  : baud rate and the enable/ready terms are sampled
//   Tn.edge : the counter either pulses-and-reloads or increments; the sticky
//             enable state tracks the (pre-edge) enable term
//   Tn.post : the pulse and the state outputs are driven
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "baud_gen_params.h"

namespace cbb_sc {
namespace baud_gen {

template <typename P = Params>
class BaudGenCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> tx_rst{"tx_rst"};
  sc_core::sc_in<bool> rx_rst{"rx_rst"};
  sc_core::sc_in<std::uint64_t> i_baudrate{"i_baudrate"};
  sc_core::sc_in<bool> i_tx_en{"i_tx_en"};
  sc_core::sc_in<bool> i_rx_en{"i_rx_en"};
  sc_core::sc_in<bool> i_tx_ready{"i_tx_ready"};
  sc_core::sc_in<bool> i_rx_ready{"i_rx_ready"};
  sc_core::sc_out<bool> o_rx_en{"o_rx_en"};
  sc_core::sc_out<bool> o_tx_baud_clk{"o_tx_baud_clk"};
  sc_core::sc_out<bool> o_rx_baud_clk{"o_rx_baud_clk"};
  sc_core::sc_out<bool> o_tx_state{"o_tx_state"};
  sc_core::sc_out<bool> o_rx_state{"o_rx_state"};

  SC_HAS_PROCESS(BaudGenCycle);
  explicit BaudGenCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(tx_eval);
    sensitive << clk.pos() << tx_rst.neg();
    SC_METHOD(rx_eval);
    sensitive << clk.pos() << rx_rst.neg();
  }

 private:
  std::uint64_t baudrate() const { return i_baudrate.read() & P::kBaudMask; }
  std::uint64_t tx_limit() const { return ((baudrate() << 3) + 7) & P::kTxCountMask; }
  std::uint64_t rx_limit() const { return baudrate() & P::kRxCountMask; }

  void tx_eval() {
    if (!tx_rst.read()) {
      is_tx_en_ = false;
      tx_baud_ = false;
      tx_count_ = 0;
    } else if (!(i_tx_en.read() || (is_tx_en_ && !i_tx_ready.read()))) {
      tx_baud_ = false;
      tx_count_ = 0;
      is_tx_en_ = false;
    } else {
      is_tx_en_ = true;
      if (tx_count_ == tx_limit()) {
        tx_baud_ = true;
        tx_count_ = 0;
      } else {
        tx_baud_ = false;
        tx_count_ = (tx_count_ + 1) & P::kTxCountMask;
      }
    }
    o_tx_baud_clk.write(tx_baud_);
    o_tx_state.write(is_tx_en_);
  }

  void rx_eval() {
    if (!rx_rst.read()) {
      is_rx_en_ = false;
      rx_baud_ = false;
      rx_count_ = 0;
    } else if (!(i_rx_en.read() || (is_rx_en_ && !i_rx_ready.read()))) {
      rx_baud_ = false;
      rx_count_ = 0;
      is_rx_en_ = false;
    } else {
      is_rx_en_ = true;
      if (rx_count_ == rx_limit()) {
        rx_baud_ = true;
        rx_count_ = 0;
      } else {
        rx_baud_ = false;
        rx_count_ = (rx_count_ + 1) & P::kRxCountMask;
      }
    }
    o_rx_baud_clk.write(rx_baud_);
    o_rx_state.write(is_rx_en_);
    o_rx_en.write(i_rx_en.read() || (is_rx_en_ && !i_rx_ready.read()));
  }

  bool is_tx_en_ = false;
  std::uint64_t tx_count_ = 0;
  bool tx_baud_ = false;
  bool is_rx_en_ = false;
  std::uint64_t rx_count_ = 0;
  bool rx_baud_ = false;
};

}  // namespace baud_gen
}  // namespace cbb_sc
