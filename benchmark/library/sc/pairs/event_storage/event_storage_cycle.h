// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `event_storage`.
//
// RTL:      benchmark/library/rtl/event_storage.sv
// Contract: benchmark/library/contracts/event_storing_0001.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// active-low reset edge):
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : every counter is written from pre-edge values only
//   Tn.post : o_data is driven from the post-edge counters (always_comb is
//             re-evaluated after the registers commit)
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "event_storage_params.h"

namespace cbb_sc {
namespace event_storage {

template <typename P = Params>
class EventStorageCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_in<bool> i_en_overflow{"i_en_overflow"};
  sc_core::sc_in<std::uint64_t> i_event{"i_event"};
  sc_core::sc_in<std::uint64_t> i_data{"i_data"};
  sc_core::sc_in<bool> i_bypass{"i_bypass"};
  sc_core::sc_in<std::uint64_t> i_raddr{"i_raddr"};
  sc_core::sc_out<std::uint64_t> o_data{"o_data"};

  SC_HAS_PROCESS(EventStorageCycle);
  explicit EventStorageCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_async_n.neg();
  }

 private:
  void reset() {
    for (int i = 0; i < P::kNumEvents; ++i) reg_bank_[i] = 0;
  }

  void update_regs() {
    for (int i = 0; i < P::kNumEvents; ++i) {
      const std::uint64_t inc = (i_event.read() >> i) & 1u;
      if (i_en_overflow.read()) {
        reg_bank_[i] = (reg_bank_[i] + inc) & P::kStrMask;  // wraps
      } else if (reg_bank_[i] == P::kSaturation) {
        // saturates: hold at all ones
      } else {
        reg_bank_[i] = (reg_bank_[i] + inc) & P::kStrMask;
      }
    }
  }

  void drive_outputs() {
    const std::uint64_t index = i_raddr.read() % P::kNumEvents;
    const std::uint64_t value =
        i_bypass.read() ? (i_data.read() & P::kStrMask) : reg_bank_[index];
    o_data.write(value);
  }

  void eval() {
    if (!rst_async_n.read()) {
      reset();
      drive_outputs();
      return;
    }
    update_regs();
    drive_outputs();
  }

  std::uint64_t reg_bank_[P::kNumEvents] = {0, 0, 0, 0};
};

}  // namespace event_storage
}  // namespace cbb_sc
