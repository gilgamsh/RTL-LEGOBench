// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `cv32e40p_lsu_monitor`.
//
// RTL:      benchmark/library/rtl/cv32e40p_lsu_monitor.sv
// Contract: benchmark/library/contracts/cv32e40p_0001.json
//
// Cycle-accurate companion with an ASYNCHRONOUS ACTIVE-LOW reset (negedge
// rst_n), modelled by the rst_n.neg() sensitivity. Every counter is written
// from its pre-edge value, so the counters advance one cycle after the event.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "cv32e40p_lsu_monitor_params.h"

namespace cbb_sc {
namespace cv32e40p_lsu_monitor {

template <typename P = Params>
class LsuMonitorCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> rst_n{"rst_n"};
  sc_core::sc_in<bool> data_req_ex_i{"data_req_ex_i"};
  sc_core::sc_in<bool> data_we_ex_i{"data_we_ex_i"};
  sc_core::sc_in<bool> data_misaligned_ex_i{"data_misaligned_ex_i"};
  sc_core::sc_in<std::uint64_t> data_atop_ex_i{"data_atop_ex_i"};
  sc_core::sc_in<bool> data_gnt_i{"data_gnt_i"};
  sc_core::sc_out<std::uint64_t> store_count{"store_count"};
  sc_core::sc_out<std::uint64_t> load_count{"load_count"};
  sc_core::sc_out<std::uint64_t> misaligned_count{"misaligned_count"};
  sc_core::sc_out<std::uint64_t> atomic_count{"atomic_count"};
  sc_core::sc_out<std::uint64_t> stall_count{"stall_count"};

  SC_HAS_PROCESS(LsuMonitorCycle);
  explicit LsuMonitorCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << rst_n.neg();
  }

 private:
  void eval() {
    if (!rst_n.read()) {
      store_ = load_ = misaligned_ = atomic_ = stall_ = 0;
    } else if (data_req_ex_i.read()) {
      if (data_we_ex_i.read()) {
        store_ = (store_ + 1) & P::kCounterMask;
      } else {
        load_ = (load_ + 1) & P::kCounterMask;
      }
      if (data_misaligned_ex_i.read()) {
        misaligned_ = (misaligned_ + 1) & P::kCounterMask;
      }
      if ((data_atop_ex_i.read() & P::kAtopMask) != 0) {
        atomic_ = (atomic_ + 1) & P::kCounterMask;
      }
      if (!data_gnt_i.read()) {
        stall_ = (stall_ + 1) & P::kCounterMask;
      }
    }
    store_count.write(store_);
    load_count.write(load_);
    misaligned_count.write(misaligned_);
    atomic_count.write(atomic_);
    stall_count.write(stall_);
  }

  std::uint64_t store_ = 0;
  std::uint64_t load_ = 0;
  std::uint64_t misaligned_ = 0;
  std::uint64_t atomic_ = 0;
  std::uint64_t stall_ = 0;
};

}  // namespace cv32e40p_lsu_monitor
}  // namespace cbb_sc
