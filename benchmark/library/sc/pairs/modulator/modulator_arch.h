// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `modulator`.
//
// RTL:      benchmark/library/rtl/modulator.sv
// Contract: benchmark/library/contracts/low_power_channel_0001.json
//
// Architecture-level companion: a free-running counter that only advances while
// `enable` is high, cleared by a synchronous reset. mod_signal is the counter
// itself, so the contract view has no latency.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "modulator_params.h"

namespace cbb_sc {
namespace modulator {

struct ModRequest {
  bool rst = false;
  bool enable = false;
};

struct ModResponse {
  std::uint64_t mod_signal = 0;
};

inline std::ostream& operator<<(std::ostream& os, const ModRequest& request) {
  return os << "ModRequest{rst=" << request.rst << ",enable=" << request.enable << "}";
}

inline std::ostream& operator<<(std::ostream& os, const ModResponse& response) {
  return os << "ModResponse{mod_signal=" << response.mod_signal << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct ModulatorContractView {
  std::uint64_t counter = 0;

  ModResponse apply(const ModRequest& request) {
    if (request.rst) {
      counter = 0;
    } else if (request.enable) {
      counter = (counter + 1) & P::kMask;
    }
    ModResponse response;
    response.mod_signal = counter;
    return response;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ModulatorArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<ModRequest> req{"req"};
  sc_core::sc_fifo_out<ModResponse> rsp{"rsp"};

  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(ModulatorArch);
  explicit ModulatorArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    ModulatorContractView<P> view;
    while (true) {
      const ModRequest request = req.read();
      rsp.write(view.apply(request));
    }
  }
};

}  // namespace modulator
}  // namespace cbb_sc
