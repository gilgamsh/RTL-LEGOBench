// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `gcd_controlpath_4`.
//
// RTL:      benchmark/library/rtl/gcd_controlpath_4.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Architecture-level companion: the contract view of a control path is its
// transition table, exposed untimed. It deliberately holds no clock; M_P
// carries the cycle-accurate registers.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "gcd_controlpath_4_params.h"

namespace cbb_sc {
namespace gcd_controlpath_4 {

struct CtrlRequest {
  bool go = false;
  bool equal = false;
  bool greater_than = false;
};

struct CtrlResponse {
  std::uint8_t state = kS0;
  bool done = false;
};

inline std::ostream& operator<<(std::ostream& os, const CtrlRequest& request) {
  return os << "CtrlRequest{go=" << request.go << ",equal=" << request.equal
            << ",greater_than=" << request.greater_than << "}";
}

inline std::ostream& operator<<(std::ostream& os, const CtrlResponse& response) {
  return os << "CtrlResponse{state=" << static_cast<int>(response.state)
            << ",done=" << response.done << "}";
}

// Contract-level transition table, usable without a simulation kernel.
template <typename P = Params>
struct CtrlContractView {
  static std::uint8_t next_state(std::uint8_t state, bool go, bool equal,
                                 bool greater_than) {
    switch (state & P::kStateMask) {
      case kS0:
        if (!go) return kS0;
        if (equal) return kS1;
        return greater_than ? kS2 : kS3;
      case kS1: return kS0;
      case kS2:
        if (equal) return kS1;
        return greater_than ? kS2 : kS3;
      case kS3:
        if (equal) return kS1;
        return greater_than ? kS2 : kS3;
      default: return kS0;
    }
  }

  // Untimed, stateful step view: one architectural transaction = one edge.
  // `done` is registered from the pre-edge state, matching the RTL.
  struct StepView {
    std::uint8_t state = kS0;
    bool done = false;

    void reset() {
      state = kS0;
      done = false;
    }

    CtrlResponse step(bool rst, bool go, bool equal, bool greater_than) {
      if (rst) {
        reset();
        return CtrlResponse{state, done};
      }
      const std::uint8_t prev = state;
      state = next_state(prev, go, equal, greater_than);
      done = (prev == kS1);
      return CtrlResponse{state, done};
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class GcdControlpath4Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<CtrlRequest> req{"req"};
  sc_core::sc_fifo_out<CtrlResponse> rsp{"rsp"};

  SC_HAS_PROCESS(GcdControlpath4Arch);
  explicit GcdControlpath4Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename CtrlContractView<P>::StepView view;
    while (true) {
      const CtrlRequest request = req.read();
      const CtrlResponse response =
          view.step(false, request.go, request.equal, request.greater_than);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace gcd_controlpath_4
}  // namespace cbb_sc
