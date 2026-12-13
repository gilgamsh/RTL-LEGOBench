// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `rvx_spi` (RTL module rvx_spi).
//
// RTL:      benchmark/library/rtl/rvx_spi.sv
// Contract: none (the RTL is the contract).
//
// Architecture-level companion: the contract view of an SPI master is a
// configuration register file (CPOL/CPHA/chip select/clock divider), an 8-bit
// shift register clocked one bit per SPI clock period (MSB first) with a
// matching receive shifter, and a BUSY status bit.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "rvx_spi_params.h"

namespace cbb_sc {
namespace rvx_spi {

struct SpiRequest {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
  bool poci = false;
};

struct SpiResponse {
  std::uint64_t read_data = 0;
  bool read_response = false;
  bool write_response = false;
  bool sclk = false;
  bool pico = false;
  std::uint64_t cs = 0;
  bool busy = false;
};

inline std::ostream& operator<<(std::ostream& os, const SpiRequest& request) {
  return os << "SpiRequest{addr=" << request.address
            << ",rd=" << request.read_request << ",wr=" << request.write_request
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const SpiResponse& response) {
  return os << "SpiResponse{read_data=0x" << std::hex << response.read_data
            << std::dec << ",sclk=" << response.sclk << ",busy=" << response.busy
            << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct SpiContractView {
  struct StepView {
    bool tx_start = false;
    bool cpol = false;
    bool cpha = false;
    bool clk_edge = false;
    std::uint64_t state = P::kSpiReady;
    std::uint64_t next_state = P::kSpiReady;
    std::uint64_t bit_count = 7;
    std::uint64_t tx_reg = 0;
    std::uint64_t rx_reg = 0;
    std::uint64_t chip_select = 0xFF;
    std::uint64_t cycle_counter = 0;
    std::uint64_t clock_div = 0;
    bool sclk_internal = false;
    bool pico_internal = false;
    std::uint64_t cs_internal = 1;
    // Registered outputs.
    bool sclk = false;
    bool pico = false;
    std::uint64_t cs = 1;
    std::uint64_t read_data = 0;
    bool read_response = false;
    bool write_response = false;

    void reset() {
      tx_start = false;
      cpol = false;
      cpha = false;
      clk_edge = false;
      state = P::kSpiReady;
      next_state = P::kSpiReady;
      bit_count = 7;
      tx_reg = 0;
      rx_reg = 0;
      chip_select = 0xFF;
      cycle_counter = 0;
      clock_div = 0;
      sclk_internal = false;
      pico_internal = false;
      cs_internal = 1;
      sclk = false;
      pico = false;
      cs = 1;
      read_data = P::kUnmappedRead;
      read_response = false;
      write_response = false;
    }

    bool busy_bit() const { return state == P::kSpiCpol || state == P::kSpiCpolN; }

    void compute_comb() {
      cs_internal = 0;
      for (int i = 0; i < P::kNumChipSelect; ++i) {
        if ((chip_select & 0xFFu) == static_cast<std::uint64_t>(i)) {
          cs_internal &= ~(std::uint64_t{1} << i);
        } else {
          cs_internal |= (std::uint64_t{1} << i);
        }
      }
      switch (state) {
        case P::kSpiReady:
          sclk_internal = cpol;
          pico_internal = ((tx_reg >> 7) & 1u) != 0;
          next_state = tx_start ? (cpha ? P::kSpiCpolN : P::kSpiCpol) : state;
          break;
        case P::kSpiCpol:
          sclk_internal = cpol;
          pico_internal = ((tx_reg >> (bit_count & 0x7u)) & 1u) != 0;
          next_state = (cycle_counter < clock_div)
                           ? state
                           : ((bit_count == 0 && cpha) ? P::kSpiIdle : P::kSpiCpolN);
          break;
        case P::kSpiCpolN:
          sclk_internal = !cpol;
          pico_internal = ((tx_reg >> (bit_count & 0x7u)) & 1u) != 0;
          next_state = (cycle_counter < clock_div)
                           ? state
                           : ((bit_count == 0 && !cpha) ? P::kSpiIdle : P::kSpiCpol);
          break;
        case P::kSpiIdle:
          sclk_internal = cpol;
          pico_internal = (tx_reg & 1u) != 0;
          next_state = (chip_select == 0xFF)
                           ? P::kSpiReady
                           : (tx_start ? (cpha ? P::kSpiCpolN : P::kSpiCpol) : state);
          break;
        default:
          sclk_internal = cpol;
          pico_internal = ((tx_reg >> 7) & 1u) != 0;
          next_state = tx_start ? P::kSpiCpol : state;
          break;
      }
    }

    SpiResponse step(const SpiRequest& request) {
      if (request.reset) {
        reset();
        return snapshot();
      }
      compute_comb();
      const std::uint64_t address = request.address & mask_of(P::kAddressWidth);
      const std::uint64_t data = request.write_data & 0xFFu;
      const bool valid = P::valid_write(request.write_request, request.write_strobe);
      const bool rd = request.read_request;

      // Pre-edge values for the read data register.
      const std::uint64_t rx_reg_pre = rx_reg;
      const bool cpol_pre = cpol;
      const bool cpha_pre = cpha;
      const std::uint64_t chip_select_pre = chip_select;
      const std::uint64_t clock_div_pre = clock_div;
      const bool busy_pre = busy_bit();

      // Configuration registers.
      if (address == P::kRegCpol && valid) cpol = (data & 1u) != 0;
      if (address == P::kRegCpha && valid) cpha = (data & 1u) != 0;
      if (address == P::kRegChipSelect && valid) chip_select = data;
      if (address == P::kRegClockConf && valid) clock_div = data;

      // Transmit register.
      if (address == P::kRegWdata && valid) {
        if (state == P::kSpiReady || state == P::kSpiIdle) {
          tx_reg = data;
          tx_start = true;
        }
      } else if (state == P::kSpiCpol || state == P::kSpiCpolN) {
        tx_start = false;
      }

      // State register.
      const bool state_reset = (chip_select == 0xFF);
      const std::uint64_t prev_state = state;
      state = state_reset ? P::kSpiReady : next_state;

      // Cycle counter.
      if (prev_state == P::kSpiReady || prev_state == P::kSpiIdle) {
        cycle_counter = 0;
      } else if ((prev_state == P::kSpiCpol && next_state == P::kSpiCpolN) ||
                 (prev_state == P::kSpiCpolN && next_state == P::kSpiCpol)) {
        cycle_counter = 0;
      } else {
        cycle_counter = (cycle_counter + 1) & 0xFFu;
      }

      // Bit counter.
      if (prev_state == P::kSpiReady || prev_state == P::kSpiIdle) {
        bit_count = 7;
      } else if (!cpha_pre && prev_state == P::kSpiCpolN &&
                 next_state == P::kSpiCpol) {
        bit_count = (bit_count - 1) & 0xFu;
      } else if (cpha_pre && prev_state == P::kSpiCpol &&
                 next_state == P::kSpiCpolN) {
        bit_count = (bit_count - 1) & 0xFu;
      }

      // Output registers.
      sclk = sclk_internal;
      pico = pico_internal;
      cs = cs_internal;

      // Receive shifter: the sampled clock is cpol^cpha ? !sclk : sclk.
      const bool clk_edge_next = (cpol_pre ^ cpha_pre) ? !sclk_internal : sclk_internal;
      if (!clk_edge && clk_edge_next) {
        rx_reg = ((request.poci ? 1u : 0u) << 7) | (rx_reg >> 1);
      }
      clk_edge = clk_edge_next;

      // Read data and responses.
      if (rd) {
        switch (address) {
          case P::kRegCpol: read_data = cpol_pre ? 1u : 0u; break;
          case P::kRegCpha: read_data = cpha_pre ? 1u : 0u; break;
          case P::kRegChipSelect: read_data = chip_select_pre; break;
          case P::kRegClockConf: read_data = clock_div_pre; break;
          case P::kRegRdata: read_data = rx_reg_pre; break;
          case P::kRegBusy: read_data = busy_pre ? 1u : 0u; break;
          default: read_data = P::kUnmappedRead; break;
        }
      } else {
        read_data = P::kUnmappedRead;
      }
      read_response = rd;
      write_response = request.write_request;
      return snapshot();
    }

    SpiResponse snapshot() const {
      SpiResponse rsp;
      rsp.read_data = read_data;
      rsp.read_response = read_response;
      rsp.write_response = write_response;
      rsp.sclk = sclk;
      rsp.pico = pico;
      rsp.cs = cs;
      rsp.busy = busy_bit();
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RvxSpiArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<SpiRequest> req{"req"};
  sc_core::sc_fifo_out<SpiResponse> rsp{"rsp"};

  static constexpr int kResponseLatency = 1;

  SC_HAS_PROCESS(RvxSpiArch);
  explicit RvxSpiArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename SpiContractView<P>::StepView view;
    while (true) {
      const SpiRequest request = req.read();
      const SpiResponse response = view.step(request);
      wait(kResponseLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rvx_spi
}  // namespace cbb_sc
