// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `areset_sync`.
//
// RTL:      benchmark/library/rtl/areset_sync.sv
// Contract: none.
//
// Architecture-level view of a reset synchronizer: the input reset asserts
// asynchronously (immediately, without a clock) and de-asserts synchronously
// after STAGES destination-clock edges.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "areset_sync_params.h"

namespace cbb_sc {
namespace areset_sync {

template <typename P = Params>
struct AresetSyncContractView {
  std::array<bool, P::kStages> pipe{};

  // Asynchronous assert: takes effect without a clock edge.
  void assert_reset() {
    pipe.fill(P::kRstPol != 0);
  }

  bool output() const { return pipe[static_cast<std::size_t>(P::kStages - 1)]; }

  // One destination-clock edge.
  bool apply(bool i_rst_async) {
    const bool reset = (i_rst_async != false) ^ (P::kRstPol != 0);
    if (!reset) {
      assert_reset();
    } else {
      for (int i = P::kStages - 1; i > 0; --i) {
        pipe[static_cast<std::size_t>(i)] = pipe[static_cast<std::size_t>(i - 1)];
      }
      pipe[0] = P::kRstPol == 0;
    }
    return output();
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class AresetSyncArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<bool> i_rst_async{"i_rst_async"};
  sc_core::sc_fifo_out<bool> o_rst_sync{"o_rst_sync"};

  static constexpr int kLatencyCycles = P::kLatency;

  SC_HAS_PROCESS(AresetSyncArch);
  explicit AresetSyncArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    AresetSyncContractView<P> view;
    while (true) {
      const bool in = i_rst_async.read();
      wait(P::kLatency * sc_core::sc_time(10, sc_core::SC_NS));
      o_rst_sync.write(view.apply(in));
    }
  }
};

}  // namespace areset_sync
}  // namespace cbb_sc
