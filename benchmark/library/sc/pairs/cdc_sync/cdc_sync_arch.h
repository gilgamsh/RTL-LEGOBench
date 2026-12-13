// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `cdc_sync`.
//
// RTL:      benchmark/library/rtl/cdc_sync.sv
// Contract: none (module list only); the RTL is the source of truth.
//
// Architecture-level companion: the contract view is a bit-delay line of
// STAGES destination-clock edges, with the RTL's asynchronous active-low reset.
// It carries no timing; M_P owns the cycle behaviour.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "cdc_sync_params.h"

namespace cbb_sc {
namespace cdc_sync {

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct CdcSyncContractView {
  std::array<bool, P::kStages> pipe{};

  void reset() { pipe.fill(false); }

  // One destination-clock edge: returns the output visible after the edge.
  bool apply(bool i_sig) {
    for (int i = P::kStages - 1; i > 0; --i) {
      pipe[static_cast<std::size_t>(i)] = pipe[static_cast<std::size_t>(i - 1)];
    }
    pipe[0] = i_sig;
    return pipe[static_cast<std::size_t>(P::kStages - 1)];
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class CdcSyncArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<bool> i_sig{"i_sig"};
  sc_core::sc_fifo_out<bool> o_sig_sync{"o_sig_sync"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(CdcSyncArch);
  explicit CdcSyncArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    CdcSyncContractView<P> view;
    while (true) {
      const bool in = i_sig.read();
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      o_sig_sync.write(view.apply(in));
    }
  }
};

}  // namespace cdc_sync
}  // namespace cbb_sc
