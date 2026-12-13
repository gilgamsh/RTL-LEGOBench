// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `rvx_gpio` (RTL module rvx_gpio).
//
// RTL:      benchmark/library/rtl/rvx_gpio.sv
// Contract: none (the RTL is the contract).
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's always
// blocks:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : oe/out and the bus registers are written from pre-edge values;
//             the write decode (oe_update/out_update/clr_update/set_update) is
//             combinational and requires an aligned word-sized write
//   Tn.post : read_data/responses/gpio_oe/gpio_output are driven from the
//             post-edge registers
//
// read_data only updates on an aligned read_request that hits a mapped
// register; otherwise it holds.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rvx_gpio_params.h"

namespace cbb_sc {
namespace rvx_gpio {

template <typename P = Params>
class RvxGpioCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_in<bool> read_request{"read_request"};
  sc_core::sc_in<std::uint64_t> write_data{"write_data"};
  sc_core::sc_in<std::uint64_t> write_strobe{"write_strobe"};
  sc_core::sc_in<bool> write_request{"write_request"};
  sc_core::sc_in<std::uint64_t> gpio_input{"gpio_input"};
  sc_core::sc_out<std::uint64_t> read_data{"read_data"};
  sc_core::sc_out<bool> read_response{"read_response"};
  sc_core::sc_out<bool> write_response{"write_response"};
  sc_core::sc_out<std::uint64_t> gpio_oe{"gpio_oe"};
  sc_core::sc_out<std::uint64_t> gpio_output{"gpio_output"};

  SC_HAS_PROCESS(RvxGpioCycle);
  explicit RvxGpioCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

 private:
  void reset_all() {
    oe_ = 0;
    out_ = 0;
    read_data_ = 0;
    read_response_ = false;
    write_response_ = false;
  }

  void eval() {
    if (reset.read()) {
      reset_all();
      drive_outputs();
      return;
    }
    const std::uint64_t address = rw_address.read() & mask_of(P::kAddressWidth);
    const std::uint64_t reg = P::reg_address(address);
    const bool aligned = P::aligned(address);
    const std::uint64_t data = write_data.read() & P::kGpioMask;

    // always @(*): the write decode.
    bool oe_update = false, out_update = false, clr_update = false, set_update = false;
    if (write_request.read() && aligned && P::word_strobe(write_strobe.read())) {
      switch (reg) {
        case P::kRegOe: oe_update = true; break;
        case P::kRegOut: out_update = true; break;
        case P::kRegClr: clr_update = true; break;
        case P::kRegSet: set_update = true; break;
        default: break;
      }
    }
    // Register updates, all from the pre-edge values of oe/out.
    if (oe_update) oe_ = data;
    if (out_update) out_ = data;
    if (clr_update) out_ = out_ & ~data & P::kGpioMask;
    if (set_update) out_ = out_ | data;

    if (read_request.read() && aligned) {
      switch (reg) {
        case P::kRegIn: read_data_ = gpio_input.read() & P::kGpioMask; break;
        case P::kRegOe: read_data_ = oe_ & P::kGpioMask; break;
        case P::kRegOut: read_data_ = out_ & P::kGpioMask; break;
        case P::kRegClr:
        case P::kRegSet: read_data_ = 0; break;
        default: break;  // unmapped: hold
      }
    }

    read_response_ = read_request.read();
    write_response_ = write_request.read();
    drive_outputs();
  }

  void drive_outputs() {
    read_data.write(read_data_);
    read_response.write(read_response_);
    write_response.write(write_response_);
    gpio_oe.write(oe_ & P::kGpioMask);
    gpio_output.write(out_ & P::kGpioMask);
  }

  std::uint64_t oe_ = 0;
  std::uint64_t out_ = 0;
  std::uint64_t read_data_ = 0;
  bool read_response_ = false;
  bool write_response_ = false;
};

}  // namespace rvx_gpio
}  // namespace cbb_sc
