// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `rvx_spi` (RTL module rvx_spi).
//
// RTL:      benchmark/library/rtl/rvx_spi.sv
// Contract: none (the RTL is the contract).
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's always
// blocks:
//
//   Tn.pre  : inputs and register values sampled at the posedge; the always @*
//             block computes cs/sclk/pico and next_state from the pre-edge state
//   Tn.edge : every register is written from pre-edge values only
//   Tn.post : the sclk/pico/cs registers and the read data are driven from the
//             post-edge values; BUSY is combinational on the post-edge state
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rvx_spi_params.h"

namespace cbb_sc {
namespace rvx_spi {

template <typename P = Params>
class RvxSpiCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_in<bool> read_request{"read_request"};
  sc_core::sc_in<std::uint64_t> write_data{"write_data"};
  sc_core::sc_in<std::uint64_t> write_strobe{"write_strobe"};
  sc_core::sc_in<bool> write_request{"write_request"};
  sc_core::sc_in<bool> poci{"poci"};
  sc_core::sc_out<std::uint64_t> read_data{"read_data"};
  sc_core::sc_out<bool> read_response{"read_response"};
  sc_core::sc_out<bool> write_response{"write_response"};
  sc_core::sc_out<bool> sclk{"sclk"};
  sc_core::sc_out<bool> pico{"pico"};
  sc_core::sc_out<std::uint64_t> cs{"cs"};

  SC_HAS_PROCESS(RvxSpiCycle);
  explicit RvxSpiCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

 private:
  void reset_all() {
    tx_start_ = false;
    cpol_ = false;
    cpha_ = false;
    clk_edge_ = false;
    state_ = P::kSpiReady;
    next_state_ = P::kSpiReady;
    bit_count_ = 7;
    tx_reg_ = 0;
    rx_reg_ = 0;
    chip_select_ = 0xFF;
    cycle_counter_ = 0;
    clock_div_ = 0;
    sclk_ = false;
    pico_ = false;
    cs_ = 1;
    read_data_ = P::kUnmappedRead;
    read_response_ = false;
    write_response_ = false;
  }

  bool busy_bit() const {
    return state_ == P::kSpiCpol || state_ == P::kSpiCpolN;
  }

  // always @(*): the state/output combinational block.
  void compute_comb() {
    cs_internal_ = 0;
    for (int i = 0; i < P::kNumChipSelect; ++i) {
      if ((chip_select_ & 0xFFu) == static_cast<std::uint64_t>(i)) {
        cs_internal_ &= ~(std::uint64_t{1} << i);
      } else {
        cs_internal_ |= (std::uint64_t{1} << i);
      }
    }
    switch (state_) {
      case P::kSpiReady:
        sclk_internal_ = cpol_;
        pico_internal_ = ((tx_reg_ >> 7) & 1u) != 0;
        next_state_ = tx_start_ ? (cpha_ ? P::kSpiCpolN : P::kSpiCpol) : state_;
        break;
      case P::kSpiCpol:
        sclk_internal_ = cpol_;
        pico_internal_ = ((tx_reg_ >> (bit_count_ & 0x7u)) & 1u) != 0;
        next_state_ = (cycle_counter_ < clock_div_)
                          ? state_
                          : ((bit_count_ == 0 && cpha_) ? P::kSpiIdle : P::kSpiCpolN);
        break;
      case P::kSpiCpolN:
        sclk_internal_ = !cpol_;
        pico_internal_ = ((tx_reg_ >> (bit_count_ & 0x7u)) & 1u) != 0;
        next_state_ = (cycle_counter_ < clock_div_)
                          ? state_
                          : ((bit_count_ == 0 && !cpha_) ? P::kSpiIdle : P::kSpiCpol);
        break;
      case P::kSpiIdle:
        sclk_internal_ = cpol_;
        pico_internal_ = (tx_reg_ & 1u) != 0;
        next_state_ = (chip_select_ == 0xFF)
                          ? P::kSpiReady
                          : (tx_start_ ? (cpha_ ? P::kSpiCpolN : P::kSpiCpol) : state_);
        break;
      default:
        sclk_internal_ = cpol_;
        pico_internal_ = ((tx_reg_ >> 7) & 1u) != 0;
        next_state_ = tx_start_ ? P::kSpiCpol : state_;
        break;
    }
    clk_edge_next_ = (cpol_ ^ cpha_) ? !sclk_internal_ : sclk_internal_;
  }

  void eval() {
    if (reset.read()) {
      reset_all();
      drive_outputs();
      return;
    }
    compute_comb();
    const std::uint64_t address = rw_address.read() & mask_of(P::kAddressWidth);
    const std::uint64_t data = write_data.read() & 0xFFu;
    const bool valid = P::valid_write(write_request.read(), write_strobe.read());
    const bool rd = read_request.read();

    // Pre-edge values for the read-data register.
    const std::uint64_t rx_reg_pre = rx_reg_;
    const bool cpol_pre = cpol_;
    const bool cpha_pre = cpha_;
    const std::uint64_t chip_select_pre = chip_select_;
    const std::uint64_t clock_div_pre = clock_div_;
    const bool busy_pre = busy_bit();

    if (address == P::kRegCpol && valid) cpol_ = (data & 1u) != 0;
    if (address == P::kRegCpha && valid) cpha_ = (data & 1u) != 0;
    if (address == P::kRegChipSelect && valid) chip_select_ = data;
    if (address == P::kRegClockConf && valid) clock_div_ = data;

    if (address == P::kRegWdata && valid) {
      if (state_ == P::kSpiReady || state_ == P::kSpiIdle) {
        tx_reg_ = data;
        tx_start_ = true;
      }
    } else if (state_ == P::kSpiCpol || state_ == P::kSpiCpolN) {
      tx_start_ = false;
    }

    const std::uint64_t prev_state = state_;
    state_ = (chip_select_ == 0xFF) ? P::kSpiReady : next_state_;

    if (prev_state == P::kSpiReady || prev_state == P::kSpiIdle) {
      cycle_counter_ = 0;
    } else if ((prev_state == P::kSpiCpol && next_state_ == P::kSpiCpolN) ||
               (prev_state == P::kSpiCpolN && next_state_ == P::kSpiCpol)) {
      cycle_counter_ = 0;
    } else {
      cycle_counter_ = (cycle_counter_ + 1) & 0xFFu;
    }

    if (prev_state == P::kSpiReady || prev_state == P::kSpiIdle) {
      bit_count_ = 7;
    } else if (!cpha_pre && prev_state == P::kSpiCpolN &&
               next_state_ == P::kSpiCpol) {
      bit_count_ = (bit_count_ - 1) & 0xFu;
    } else if (cpha_pre && prev_state == P::kSpiCpol &&
               next_state_ == P::kSpiCpolN) {
      bit_count_ = (bit_count_ - 1) & 0xFu;
    }

    sclk_ = sclk_internal_;
    pico_ = pico_internal_;
    cs_ = cs_internal_;

    if (!clk_edge_ && clk_edge_next_) {
      rx_reg_ = ((poci.read() ? 1u : 0u) << 7) | (rx_reg_ >> 1);
    }
    clk_edge_ = clk_edge_next_;

    if (rd) {
      switch (address) {
        case P::kRegCpol: read_data_ = cpol_pre ? 1u : 0u; break;
        case P::kRegCpha: read_data_ = cpha_pre ? 1u : 0u; break;
        case P::kRegChipSelect: read_data_ = chip_select_pre; break;
        case P::kRegClockConf: read_data_ = clock_div_pre; break;
        case P::kRegRdata: read_data_ = rx_reg_pre; break;
        case P::kRegBusy: read_data_ = busy_pre ? 1u : 0u; break;
        default: read_data_ = P::kUnmappedRead; break;
      }
    } else {
      read_data_ = P::kUnmappedRead;
    }
    read_response_ = rd;
    write_response_ = write_request.read();
    drive_outputs();
  }

  void drive_outputs() {
    read_data.write(read_data_);
    read_response.write(read_response_);
    write_response.write(write_response_);
    sclk.write(sclk_);
    pico.write(pico_);
    cs.write(cs_);
  }

  bool tx_start_ = false;
  bool cpol_ = false;
  bool cpha_ = false;
  bool clk_edge_ = false;
  std::uint64_t state_ = P::kSpiReady;
  std::uint64_t next_state_ = P::kSpiReady;
  std::uint64_t bit_count_ = 7;
  std::uint64_t tx_reg_ = 0;
  std::uint64_t rx_reg_ = 0;
  std::uint64_t chip_select_ = 0xFF;
  std::uint64_t cycle_counter_ = 0;
  std::uint64_t clock_div_ = 0;
  bool sclk_internal_ = false;
  bool pico_internal_ = false;
  std::uint64_t cs_internal_ = 1;
  bool clk_edge_next_ = false;
  bool sclk_ = false;
  bool pico_ = false;
  std::uint64_t cs_ = 1;
  std::uint64_t read_data_ = 0;
  bool read_response_ = false;
  bool write_response_ = false;
};

}  // namespace rvx_spi
}  // namespace cbb_sc
