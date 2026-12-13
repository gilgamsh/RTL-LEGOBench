// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `gcd_datapath_5`.
//
// RTL:      benchmark/library/rtl/gcd_datapath_5.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Architecture-level companion: the contract view of a datapath is the
// combinational relation it exposes (equal/greater_than from the operands, and
// the OUT latch) plus its register update rules, exposed untimed.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "gcd_datapath_5_params.h"

namespace cbb_sc {
namespace gcd_datapath_5 {

struct DpRequest {
  std::uint8_t state = kS0;
  std::uint64_t a = 0;
  std::uint64_t b = 0;
};

struct DpResponse {
  bool equal = false;
  bool greater_than = false;
  std::uint64_t out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DpRequest& request) {
  return os << "DpRequest{state=" << static_cast<int>(request.state)
            << ",a=" << request.a << ",b=" << request.b << "}";
}

inline std::ostream& operator<<(std::ostream& os, const DpResponse& response) {
  return os << "DpResponse{equal=" << response.equal
            << ",greater_than=" << response.greater_than
            << ",out=" << response.out << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct Datapath5ContractView {
  // RTL: in S0 the comparison uses the input operands, otherwise the
  // registered operands. equal also treats a zero operand as equal.
  static void compare(std::uint8_t state, std::uint64_t a, std::uint64_t b,
                      std::uint64_t a_ff, std::uint64_t b_ff, bool& equal,
                      bool& greater_than) {
    const std::uint64_t x = (state == kS0) ? (a & P::kMask) : a_ff;
    const std::uint64_t y = (state == kS0) ? (b & P::kMask) : b_ff;
    equal = (x == y) || (x == 0) || (y == 0);
    greater_than = x > y;
  }

  // Untimed, stateful step view: one architectural transaction = one edge.
  struct StepView {
    std::uint64_t a_ff = 0;
    std::uint64_t b_ff = 0;
    std::uint64_t out_ff = 0;

    void reset() {
      a_ff = 0;
      b_ff = 0;
      out_ff = 0;
    }

    DpResponse step(bool rst, std::uint8_t state, std::uint64_t a,
                    std::uint64_t b) {
      a &= P::kMask;
      b &= P::kMask;
      // Pre-edge comb drives the register updates...
      bool eq = false, gt = false;
      compare(state, a, b, a_ff, b_ff, eq, gt);
      if (rst) {
        reset();
      } else {
        std::uint64_t n_a = a_ff, n_b = b_ff, n_out = out_ff;
        switch (state) {
          case kS0: n_a = a; n_b = b; break;
          case kS1: n_out = (a_ff == 0) ? b_ff : a_ff; break;
          case kS2:
            if (gt) n_a = (a_ff - b_ff) & P::kMask;
            break;
          case kS3:
            if (!eq && !gt) n_b = (b_ff - a_ff) & P::kMask;
            break;
          default: n_a = 0; n_b = 0; n_out = 0; break;
        }
        a_ff = n_a;
        b_ff = n_b;
        out_ff = n_out;
      }
      // ...but the combinational outputs seen after the edge are re-evaluated
      // from the post-edge registers, which is what the co-simulation samples.
      DpResponse rsp;
      compare(state, a, b, a_ff, b_ff, rsp.equal, rsp.greater_than);
      rsp.out = out_ff;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class GcdDatapath5Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<DpRequest> req{"req"};
  sc_core::sc_fifo_out<DpResponse> rsp{"rsp"};

  SC_HAS_PROCESS(GcdDatapath5Arch);
  explicit GcdDatapath5Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename Datapath5ContractView<P>::StepView view;
    while (true) {
      const DpRequest request = req.read();
      const DpResponse response =
          view.step(false, request.state, request.a, request.b);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace gcd_datapath_5
}  // namespace cbb_sc
