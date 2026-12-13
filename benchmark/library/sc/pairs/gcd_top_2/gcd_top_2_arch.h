// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `gcd_top_2`.
//
// RTL:      benchmark/library/rtl/gcd_top_2.sv
//           benchmark/library/rtl/gcd_controlpath_4.sv
//           benchmark/library/rtl/gcd_datapath_5.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Architecture-level companion: untimed contract view. It resolves one
// `go`-triggered transaction to the contract result (the non-negative integer
// GCD, gcd(0,0)=0) and to the architectural latency the RTL schedule implies.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "gcd_top_2_params.h"

namespace cbb_sc {
namespace gcd_top_2 {

struct GcdRequest {
  std::uint64_t a = 0;
  std::uint64_t b = 0;
};

struct GcdResponse {
  std::uint64_t value = 0;  // OUT at the `done` cycle
  int latency = 0;          // cycles from the go-sampled edge to the done edge
  bool done = true;
};

inline std::ostream& operator<<(std::ostream& os, const GcdRequest& request) {
  return os << "GcdRequest{a=" << request.a << ",b=" << request.b << "}";
}

inline std::ostream& operator<<(std::ostream& os, const GcdResponse& response) {
  return os << "GcdResponse{value=" << response.value
            << ",latency=" << response.latency << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct GcdContractView {
  // Euclid: contract says "non-negative integer GCD including gcd(0,0)=0".
  // The RTL ports are WIDTH bits wide, so operands are truncated to WIDTH.
  static std::uint64_t gcd(std::uint64_t a, std::uint64_t b) {
    a &= P::kMask;
    b &= P::kMask;
    while (b != 0) {
      const std::uint64_t t = a % b;
      a = b;
      b = t;
    }
    return a;
  }

  // Architectural schedule view: mirrors controlpath_4 + datapath_5 one cycle
  // at a time, in plain integers. Datapath_5 computes `equal`/`greater_than`
  // from the *input* operands while the FSM is in S0, and from the registered
  // operands otherwise.
  static GcdResponse run(std::uint64_t a, std::uint64_t b) {
    a &= P::kMask;
    b &= P::kMask;
    std::uint8_t state = kS0;
    std::uint64_t a_ff = 0, b_ff = 0, out_ff = 0;
    GcdResponse rsp;
    for (int cycle = 0; cycle <= P::kMaxLatency + 4; ++cycle) {
      const bool go = (cycle == 0);
      const std::uint64_t eq_a = (state == kS0) ? a : a_ff;
      const std::uint64_t eq_b = (state == kS0) ? b : b_ff;
      const bool equal = (eq_a == eq_b) || (eq_a == 0) || (eq_b == 0);
      const bool greater_than = eq_a > eq_b;
      // gcd_controlpath_4.sv next_state.
      std::uint8_t next_state = state;
      switch (state) {
        case kS0:
          if (!go) next_state = kS0;
          else if (equal) next_state = kS1;
          else if (greater_than) next_state = kS2;
          else next_state = kS3;
          break;
        case kS1: next_state = kS0; break;
        case kS2:
          if (equal) next_state = kS1;
          else if (greater_than) next_state = kS2;
          else next_state = kS3;
          break;
        case kS3:
          if (equal) next_state = kS1;
          else if (greater_than) next_state = kS2;
          else next_state = kS3;
          break;
        default: next_state = kS0; break;
      }
      // gcd_datapath_5.sv always_ff (pre-edge state and registers).
      std::uint64_t n_a = a_ff, n_b = b_ff, n_out = out_ff;
      switch (state) {
        case kS0:
          n_a = a;
          n_b = b;
          break;
        case kS1:
          n_out = (a_ff == 0) ? b_ff : a_ff;
          break;
        case kS2:
          if (greater_than) n_a = a_ff - b_ff;
          break;
        case kS3:
          if (!equal && !greater_than) n_b = b_ff - a_ff;
          break;
        default:
          n_a = 0;
          n_b = 0;
          n_out = 0;
          break;
      }
      const bool next_done = (state == kS1);
      state = next_state;
      a_ff = n_a & P::kMask;
      b_ff = n_b & P::kMask;
      out_ff = n_out & P::kMask;
      if (next_done) {
        rsp.value = out_ff;
        rsp.latency = cycle;
        return rsp;
      }
    }
    rsp.done = false;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class GcdTop2Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<GcdRequest> req{"req"};
  sc_core::sc_fifo_out<GcdResponse> rsp{"rsp"};

  SC_HAS_PROCESS(GcdTop2Arch);
  explicit GcdTop2Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const GcdRequest request = req.read();
      const GcdResponse response = GcdContractView<P>::run(request.a, request.b);
      wait(response.latency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace gcd_top_2
}  // namespace cbb_sc
