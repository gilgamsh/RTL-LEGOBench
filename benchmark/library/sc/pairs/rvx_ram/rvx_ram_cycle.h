// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `rvx_ram` (RTL module rvx_ram).
//
// RTL:      benchmark/library/rtl/rvx_ram.sv
// Contract: none (the RTL is the contract).
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's four
// always blocks:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every register is written from pre-edge values only; read_data
//             latches the PRE-edge memory contents and is updated on every
//             clock, not only on read_request
//   Tn.post : read_data/read_response/write_response are driven from the
//             post-edge registers
#pragma once

#include <systemc>

#include <cstdint>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "rvx_ram_params.h"

namespace cbb_sc {
namespace rvx_ram {

template <typename P = Params>
class RvxRamCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_in<bool> read_request{"read_request"};
  sc_core::sc_in<std::uint64_t> write_data{"write_data"};
  sc_core::sc_in<std::uint64_t> write_strobe{"write_strobe"};
  sc_core::sc_in<bool> write_request{"write_request"};
  sc_core::sc_out<std::uint64_t> read_data{"read_data"};
  sc_core::sc_out<bool> read_response{"read_response"};
  sc_core::sc_out<bool> write_response{"write_response"};

  SC_HAS_PROCESS(RvxRamCycle);
  explicit RvxRamCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name), ram_(P::kWords, 0) {
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

 private:
  // Reset clears only the control/response registers; the memory contents
  // survive (the RTL clears the RAM only in its `initial` block).
  void reset_all() {
    read_data_ = 0;
    read_response_ = false;
    write_response_ = false;
  }

  void eval() {
    // reset_reg <= reset is an unconditional always block, so it tracks reset
    // even while reset is asserted.
    const bool reset_internal = reset.read() || reset_reg_;
    reset_reg_ = reset.read();
    if (reset_internal) {
      reset_all();
      drive_outputs();
      return;
    }

    const std::uint64_t address = rw_address.read() & P::kAddressMask;
    const bool invalid = P::invalid_address(address);
    const std::uint64_t index = P::word_index(address);

    // Read data latches the PRE-edge memory contents, every clock.
    read_data_ = (reset_internal || invalid) ? 0 : ram_[index];

    // Byte-strobed write, using the same pre-edge memory (non-blocking order).
    if (write_request.read() && !invalid) {
      const std::uint64_t data = write_data.read();
      const std::uint64_t strobe = write_strobe.read();
      std::uint64_t word = ram_[index];
      for (int b = 0; b < P::kStrobeWidth; ++b) {
        if ((strobe >> b) & 1u) {
          const std::uint64_t mask = std::uint64_t{0xFF} << (8 * b);
          word = (word & ~mask) | (data & mask);
        }
      }
      ram_[index] = word;
    }

    if (reset_internal) {
      read_response_ = false;
      write_response_ = false;
    } else {
      read_response_ = read_request.read();
      write_response_ = write_request.read();
    }
    drive_outputs();
  }

  void drive_outputs() {
    read_data.write(read_data_);
    read_response.write(read_response_);
    write_response.write(write_response_);
  }

  std::vector<std::uint64_t> ram_;
  bool reset_reg_ = false;
  std::uint64_t read_data_ = 0;
  bool read_response_ = false;
  bool write_response_ = false;
};

}  // namespace rvx_ram
}  // namespace cbb_sc
