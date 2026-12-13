// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `rvx_bus` (RTL module rvx_bus).
//
// RTL:      benchmark/library/rtl/rvx_bus.sv
// Contract: none (the RTL is the contract).
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL:
//
//   Tn.pre  : the address decode (device_sel) and the response mux are
//             combinational, evaluated from the pre-edge selection register
//   Tn.edge : the selection register commits
//   Tn.post : the manager response and the device request outputs follow the
//             post-edge selection register
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rvx_bus_params.h"

namespace cbb_sc {
namespace rvx_bus {

template <typename P = Params>
class RvxBusCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> manager_rw_address{"manager_rw_address"};
  sc_core::sc_in<bool> manager_read_request{"manager_read_request"};
  sc_core::sc_in<std::uint64_t> manager_write_data{"manager_write_data"};
  sc_core::sc_in<std::uint64_t> manager_write_strobe{"manager_write_strobe"};
  sc_core::sc_in<bool> manager_write_request{"manager_write_request"};
  sc_core::sc_in<std::uint64_t> device_read_data{"device_read_data"};
  sc_core::sc_in<std::uint64_t> device_read_response{"device_read_response"};
  sc_core::sc_in<std::uint64_t> device_write_response{"device_write_response"};
  sc_core::sc_out<std::uint64_t> manager_read_data{"manager_read_data"};
  sc_core::sc_out<bool> manager_read_response{"manager_read_response"};
  sc_core::sc_out<bool> manager_write_response{"manager_write_response"};
  sc_core::sc_out<std::uint64_t> device_rw_address{"device_rw_address"};
  sc_core::sc_out<std::uint64_t> device_read_request{"device_read_request"};
  sc_core::sc_out<std::uint64_t> device_write_request{"device_write_request"};
  sc_core::sc_out<std::uint64_t> device_write_data{"device_write_data"};
  sc_core::sc_out<std::uint64_t> device_write_strobe{"device_write_strobe"};

  SC_HAS_PROCESS(RvxBusCycle);
  explicit RvxBusCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

 private:
  void reset_all() { device_sel_save_ = 0; }

  void eval() {
    const std::uint64_t address = manager_rw_address.read() & P::kAddressMask;
    const bool rd = manager_read_request.read();
    const bool wr = manager_write_request.read();
    const bool reset_in = reset.read();

    // always @(*): the address decode.
    std::uint64_t sel = 0;
    for (int i = 0; i < P::kNumDevices; ++i) {
      const std::uint64_t mask = P::region_mask(i);
      if ((address & mask) == (P::kDeviceStart[i] & mask)) {
        sel |= (std::uint64_t{1} << i);
      }
    }

    // The selection register commits from pre-edge values...
    device_sel_save_ = (reset_in || !((rd || wr) && sel != 0)) ? 0 : sel;

    // ...and the combinational response mux is re-evaluated from the POST-edge
    // selection register, which is what the co-simulation samples.
    std::uint64_t read_data = 0;
    bool read_response = true;
    bool write_response = true;
    for (int i = 0; i < P::kNumDevices; ++i) {
      if ((device_sel_save_ >> i) & 1u) {
        read_data = (device_read_data.read() >> (32 * i)) & P::kDataMask;
        read_response = ((device_read_response.read() >> i) & 1u) != 0;
        write_response = ((device_write_response.read() >> i) & 1u) != 0;
      }
    }

    manager_read_data.write(read_data);
    manager_read_response.write(read_response);
    manager_write_response.write(write_response);
    device_rw_address.write(address);
    device_read_request.write(sel & (rd ? mask_of(P::kNumDevices) : 0));
    device_write_request.write(sel & (wr ? mask_of(P::kNumDevices) : 0));
    device_write_data.write(manager_write_data.read() & P::kDataMask);
    device_write_strobe.write(manager_write_strobe.read() & mask_of(4));
  }

  std::uint64_t device_sel_save_ = 0;
};

}  // namespace rvx_bus
}  // namespace cbb_sc
