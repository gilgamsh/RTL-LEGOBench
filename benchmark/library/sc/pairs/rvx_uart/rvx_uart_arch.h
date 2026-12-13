// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `rvx_uart` (RTL module rvx_uart).
//
// RTL:      benchmark/library/rtl/rvx_uart.sv
// Contract: none (the RTL is the contract).
//
// Architecture-level companion: the contract view of a UART block is a
// 10-bit transmit shifter clocked by the baud divider, an 8-bit receive
// shifter that samples a frame and raises an interrupt, a READY status bit and
// a status register, all reached through the bus register map.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "rvx_uart_params.h"

namespace cbb_sc {
namespace rvx_uart {

struct UartRequest {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  bool write_request = false;
  bool uart_rx = true;
  bool irq_response = false;
};

struct UartResponse {
  std::uint64_t read_data = 0;
  bool read_response = false;
  bool write_response = false;
  bool uart_tx = true;
  bool uart_irq = false;
};

inline std::ostream& operator<<(std::ostream& os, const UartRequest& request) {
  return os << "UartRequest{addr=" << request.address
            << ",rd=" << request.read_request << ",wr=" << request.write_request
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const UartResponse& response) {
  return os << "UartResponse{read_data=0x" << std::hex << response.read_data
            << std::dec << ",tx=" << response.uart_tx
            << ",irq=" << response.uart_irq << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct UartContractView {
  struct StepView {
    std::uint64_t tx_cycle_counter = 0;
    std::uint64_t rx_cycle_counter = 0;
    std::uint64_t tx_bit_counter = 0;
    std::uint64_t rx_bit_counter = 0;
    std::uint64_t tx_register = 0x3FF;
    std::uint64_t rx_register = 0;
    std::uint64_t rx_data = 0;
    bool rx_active = false;
    bool uart_irq = false;
    bool reset_reg = false;
    std::uint64_t read_data = 0;
    bool read_response = false;
    bool write_response = false;

    void reset() {
      tx_cycle_counter = 0;
      rx_cycle_counter = 0;
      tx_bit_counter = 0;
      rx_bit_counter = 0;
      tx_register = 0x3FF;
      rx_register = 0;
      rx_data = 0;
      rx_active = false;
      uart_irq = false;
      reset_reg = false;
      read_data = 0;
      read_response = false;
      write_response = false;
    }

    UartResponse step(const UartRequest& request) {
      const bool reset_internal = request.reset || reset_reg;
      reset_reg = request.reset;
      const std::uint64_t address = request.address & mask_of(P::kAddressWidth);
      const std::uint64_t data = request.write_data & mask_of(P::kDataWidth);
      // The read-data register is written from the PRE-edge register values.
      const std::uint64_t rx_data_pre = rx_data;
      const std::uint64_t tx_bit_counter_pre = tx_bit_counter;
      const bool uart_irq_pre = uart_irq;
      if (reset_internal) {
        tx_cycle_counter = 0;
        tx_register = 0x3FF;
        tx_bit_counter = 0;
        rx_cycle_counter = 0;
        rx_register = 0;
        rx_bit_counter = 0;
        uart_irq = false;
        rx_active = false;
        read_data = 0;
        read_response = false;
        write_response = false;
        return snapshot();
      }

      // Transmit shifter.
      if (tx_bit_counter == 0 && address == P::kRegWdata && request.write_request) {
        tx_cycle_counter = 0;
        tx_register = (std::uint64_t{1} << 9) | (data << 1);  // {1'b1, data, 1'b0}
        tx_bit_counter = 10;
      } else if (tx_cycle_counter < static_cast<std::uint64_t>(P::kCyclesPerBaud)) {
        tx_cycle_counter += 1;
      } else {
        tx_cycle_counter = 0;
        tx_register = (std::uint64_t{1} << 9) | (tx_register >> 1);
        if (tx_bit_counter > 0) tx_bit_counter -= 1;
      }

      // Receive shifter.
      if (uart_irq) {
        if (request.irq_response ||
            (address == P::kRegRdata && request.read_request)) {
          rx_cycle_counter = 0;
          rx_register = 0;
          rx_bit_counter = 0;
          uart_irq = false;
          rx_active = false;
        } else {
          rx_cycle_counter = 0;
          rx_register = 0;
          rx_bit_counter = 0;
          uart_irq = true;
          rx_active = false;
        }
      } else if (rx_bit_counter == 0 && !rx_active) {
        if (request.uart_rx) {
          rx_cycle_counter = 0;
          rx_register = 0;
          rx_bit_counter = 0;
          uart_irq = false;
          rx_active = false;
        } else if (rx_cycle_counter <
                   static_cast<std::uint64_t>(P::kHalfBaud)) {
          rx_cycle_counter += 1;
          rx_register = 0;
          rx_bit_counter = 0;
          uart_irq = false;
          rx_active = false;
        } else {
          rx_cycle_counter = 0;
          rx_register = 0;
          rx_bit_counter = 8;
          uart_irq = false;
          rx_active = true;
        }
      } else if (rx_cycle_counter < static_cast<std::uint64_t>(P::kCyclesPerBaud)) {
        rx_cycle_counter += 1;
        uart_irq = false;
        rx_active = true;
      } else {
        const std::uint64_t prev_bits = rx_bit_counter;
        const std::uint64_t prev_register = rx_register;
        rx_cycle_counter = 0;
        rx_register = ((request.uart_rx ? 1u : 0u) << 7) | (rx_register >> 1);
        if (prev_bits == 0) rx_data = prev_register;
        rx_bit_counter = prev_bits > 0 ? prev_bits - 1 : 0;
        uart_irq = (prev_bits == 0);
        rx_active = true;
      }

      // Bus responses and read data.
      read_response = request.read_request;
      write_response = request.write_request;
      if (address == P::kRegRdata && request.read_request) {
        read_data = rx_data_pre;
      } else if (address == P::kRegReady && request.read_request) {
        read_data = (tx_bit_counter_pre == 0) ? 1u : 0u;
      } else if (address == P::kRegRxstatus && request.read_request) {
        read_data = uart_irq_pre ? 1u : 0u;
      } else {
        read_data = 0;
      }
      return snapshot();
    }

    UartResponse snapshot() const {
      UartResponse rsp;
      rsp.read_data = read_data;
      rsp.read_response = read_response;
      rsp.write_response = write_response;
      rsp.uart_tx = (tx_register & 1u) != 0;
      rsp.uart_irq = uart_irq;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RvxUartArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<UartRequest> req{"req"};
  sc_core::sc_fifo_out<UartResponse> rsp{"rsp"};

  static constexpr int kResponseLatency = 1;

  SC_HAS_PROCESS(RvxUartArch);
  explicit RvxUartArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename UartContractView<P>::StepView view;
    while (true) {
      const UartRequest request = req.read();
      const UartResponse response = view.step(request);
      wait(kResponseLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rvx_uart
}  // namespace cbb_sc
