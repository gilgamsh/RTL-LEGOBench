// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `cv32e40p_lsu_monitor`.
//
// RTL:      benchmark/library/rtl/cv32e40p_lsu_monitor.sv
// Contract: benchmark/library/contracts/cv32e40p_0001.json
//
// Architecture-level companion: five saturating-free (wrapping) counters. The
// contract view answers "which counters does this LSU event advance?" without
// modelling the register transfer; M_P owns the timing.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "cv32e40p_lsu_monitor_params.h"

namespace cbb_sc {
namespace cv32e40p_lsu_monitor {

struct LsuRequest {
  bool rst_n = false;             // asynchronous active-low reset
  bool data_req = false;
  bool data_we = false;
  bool data_misaligned = false;
  std::uint64_t data_atop = 0;
  bool data_gnt = false;
};

struct LsuResponse {
  std::uint64_t store_count = 0;
  std::uint64_t load_count = 0;
  std::uint64_t misaligned_count = 0;
  std::uint64_t atomic_count = 0;
  std::uint64_t stall_count = 0;
};

inline std::ostream& operator<<(std::ostream& os, const LsuRequest& request) {
  return os << "LsuRequest{rst_n=" << request.rst_n << ",req=" << request.data_req
            << ",we=" << request.data_we << ",misaligned=" << request.data_misaligned
            << ",atop=" << request.data_atop << ",gnt=" << request.data_gnt << "}";
}

inline std::ostream& operator<<(std::ostream& os, const LsuResponse& response) {
  return os << "LsuResponse{store=" << response.store_count
            << ",load=" << response.load_count
            << ",misaligned=" << response.misaligned_count
            << ",atomic=" << response.atomic_count
            << ",stall=" << response.stall_count << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct LsuMonitorContractView {
  std::uint64_t store = 0;
  std::uint64_t load = 0;
  std::uint64_t misaligned = 0;
  std::uint64_t atomic = 0;
  std::uint64_t stall = 0;

  LsuResponse apply(const LsuRequest& request) {
    if (!request.rst_n) {
      store = load = misaligned = atomic = stall = 0;
    } else if (request.data_req) {
      if (request.data_we) {
        store = (store + 1) & P::kCounterMask;
      } else {
        load = (load + 1) & P::kCounterMask;
      }
      if (request.data_misaligned) {
        misaligned = (misaligned + 1) & P::kCounterMask;
      }
      if ((request.data_atop & P::kAtopMask) != 0) {
        atomic = (atomic + 1) & P::kCounterMask;
      }
      if (!request.data_gnt) {
        stall = (stall + 1) & P::kCounterMask;
      }
    }
    LsuResponse response;
    response.store_count = store;
    response.load_count = load;
    response.misaligned_count = misaligned;
    response.atomic_count = atomic;
    response.stall_count = stall;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class LsuMonitorArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<LsuRequest> req{"req"};
  sc_core::sc_fifo_out<LsuResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(LsuMonitorArch);
  explicit LsuMonitorArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    LsuMonitorContractView<P> view;
    while (true) {
      const LsuResponse response = view.apply(req.read());
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace cv32e40p_lsu_monitor
}  // namespace cbb_sc
