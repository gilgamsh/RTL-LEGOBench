// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `rvx_uart` (RTL module rvx_uart).
//
// RTL:      benchmark/library/rtl/rvx_uart.sv
// Contract: none (the RTL is the contract).
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's always
// blocks:
//
//   Tn.pre  : inputs and register values sampled at the posedge (the delayed
//             reset, the transmit and receive shifters, the status registers)
//   Tn.edge : every register is written from pre-edge values only; the read
//             data register is written from the PRE-edge rx_data/status
//   Tn.post : read_data/read_response/write_response/uart_tx/uart_irq are
//             driven from the post-edge registers
//
// uart_tx is a continuous assign of tx_register[0], so it uses the post-edge
// register value.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rvx_uart_params.h"

namespace cbb_sc {
namespace rvx_uart {

template <typename P = Params>
class RvxUartCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_in<bool> read_request{"read_request"};
  sc_core::sc_in<std::uint64_t> write_data{"write_data"};
  sc_core::sc_in<bool> write_request{"write_request"};
  sc_core::sc_in<bool> uart_rx{"uart_rx"};
  sc_core::sc_in<bool> uart_irq_response{"uart_irq_response"};
  sc_core::sc_out<std::uint64_t> read_data{"read_data"};
  sc_core::sc_out<bool> read_response{"read_response"};
  sc_core::sc_out<bool> write_response{"write_response"};
  sc_core::sc_out<bool> uart_tx{"uart_tx"};
  sc_core::sc_out<bool> uart_irq{"uart_irq"};

  SC_HAS_PROCESS(RvxUartCycle);
  explicit RvxUartCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

 private:
  void reset_all() {
    tx_cycle_counter_ = 0;
    tx_register_ = 0x3FF;
    tx_bit_counter_ = 0;
    rx_cycle_counter_ = 0;
    rx_register_ = 0;
    rx_data_ = 0;
    rx_bit_counter_ = 0;
    uart_irq_ = false;
    rx_active_ = false;
    read_data_ = 0;
    read_response_ = false;
    write_response_ = false;
  }

  void eval() {
    // reset_reg <= reset runs unconditionally, so it tracks reset even while
    // reset is asserted.
    const bool reset_internal = reset.read() || reset_reg_;
    reset_reg_ = reset.read();
    if (reset_internal) {
      reset_all();
      drive_outputs();
      return;
    }

    const std::uint64_t address = rw_address.read() & mask_of(P::kAddressWidth);
    const std::uint64_t data = write_data.read() & mask_of(P::kDataWidth);
    const bool wr = write_request.read();
    const bool rd = read_request.read();
    const bool rx_line = uart_rx.read();

    // Pre-edge snapshots for the read-data register.
    const std::uint64_t rx_data_pre = rx_data_;
    const std::uint64_t tx_bit_counter_pre = tx_bit_counter_;
    const bool uart_irq_pre = uart_irq_;

    // Transmit shifter.
    if (tx_bit_counter_ == 0 && address == P::kRegWdata && wr) {
      tx_cycle_counter_ = 0;
      tx_register_ = (std::uint64_t{1} << 9) | (data << 1);
      tx_bit_counter_ = 10;
    } else if (tx_cycle_counter_ < static_cast<std::uint64_t>(P::kCyclesPerBaud)) {
      tx_cycle_counter_ += 1;
    } else {
      tx_cycle_counter_ = 0;
      tx_register_ = (std::uint64_t{1} << 9) | (tx_register_ >> 1);
      if (tx_bit_counter_ > 0) tx_bit_counter_ -= 1;
    }

    // Receive shifter.
    if (uart_irq_) {
      if (uart_irq_response.read() || (address == P::kRegRdata && rd)) {
        rx_cycle_counter_ = 0;
        rx_register_ = 0;
        rx_bit_counter_ = 0;
        uart_irq_ = false;
        rx_active_ = false;
      } else {
        rx_cycle_counter_ = 0;
        rx_register_ = 0;
        rx_bit_counter_ = 0;
        uart_irq_ = true;
        rx_active_ = false;
      }
    } else if (rx_bit_counter_ == 0 && !rx_active_) {
      if (rx_line) {
        rx_cycle_counter_ = 0;
        rx_register_ = 0;
        rx_bit_counter_ = 0;
        uart_irq_ = false;
        rx_active_ = false;
      } else if (rx_cycle_counter_ < static_cast<std::uint64_t>(P::kHalfBaud)) {
        rx_cycle_counter_ += 1;
        rx_register_ = 0;
        rx_bit_counter_ = 0;
        uart_irq_ = false;
        rx_active_ = false;
      } else {
        rx_cycle_counter_ = 0;
        rx_register_ = 0;
        rx_bit_counter_ = 8;
        uart_irq_ = false;
        rx_active_ = true;
      }
    } else if (rx_cycle_counter_ < static_cast<std::uint64_t>(P::kCyclesPerBaud)) {
      rx_cycle_counter_ += 1;
      uart_irq_ = false;
      rx_active_ = true;
    } else {
      const std::uint64_t prev_bits = rx_bit_counter_;
      const std::uint64_t prev_register = rx_register_;
      rx_cycle_counter_ = 0;
      rx_register_ = ((rx_line ? 1u : 0u) << 7) | (rx_register_ >> 1);
      if (prev_bits == 0) rx_data_ = prev_register;
      rx_bit_counter_ = prev_bits > 0 ? prev_bits - 1 : 0;
      uart_irq_ = (prev_bits == 0);
      rx_active_ = true;
    }

    // Bus responses and the read-data register (from pre-edge values).
    read_response_ = rd;
    write_response_ = wr;
    if (address == P::kRegRdata && rd) {
      read_data_ = rx_data_pre;
    } else if (address == P::kRegReady && rd) {
      read_data_ = (tx_bit_counter_pre == 0) ? 1u : 0u;
    } else if (address == P::kRegRxstatus && rd) {
      read_data_ = uart_irq_pre ? 1u : 0u;
    } else {
      read_data_ = 0;
    }
    drive_outputs();
  }

  void drive_outputs() {
    read_data.write(read_data_);
    read_response.write(read_response_);
    write_response.write(write_response_);
    uart_tx.write((tx_register_ & 1u) != 0);
    uart_irq.write(uart_irq_);
  }

  std::uint64_t tx_cycle_counter_ = 0;
  std::uint64_t rx_cycle_counter_ = 0;
  std::uint64_t tx_bit_counter_ = 0;
  std::uint64_t rx_bit_counter_ = 0;
  std::uint64_t tx_register_ = 0x3FF;
  std::uint64_t rx_register_ = 0;
  std::uint64_t rx_data_ = 0;
  bool rx_active_ = false;
  bool reset_reg_ = false;
  bool uart_irq_ = false;
  std::uint64_t read_data_ = 0;
  bool read_response_ = false;
  bool write_response_ = false;
};

}  // namespace rvx_uart
}  // namespace cbb_sc
