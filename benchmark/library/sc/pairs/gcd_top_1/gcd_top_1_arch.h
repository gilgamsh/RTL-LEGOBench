// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `gcd_top_1`.
//
// RTL:      benchmark/library/rtl/gcd_top_1.sv
//           benchmark/library/rtl/gcd_controlpath_3.sv
//           benchmark/library/rtl/gcd_datapath_6.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Architecture-level companion: untimed contract view. It resolves one
// `go`-triggered transaction to the contract result (the non-negative integer
// GCD, gcd(0,0)=0) and to the architectural latency the RTL schedule implies.
// It deliberately holds no clock; that is M_P's job.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "gcd_top_1_params.h"

namespace cbb_sc {
namespace gcd_top_1 {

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

  // Architectural schedule view: mirrors the controlpath_3 + datapath_6
  // register transfers one cycle at a time, in plain integers.
  static GcdResponse run(std::uint64_t a, std::uint64_t b) {
    const std::uint64_t lane = P::kMask;
    a &= lane;
    b &= lane;
    std::uint8_t state = kS0;
    std::uint64_t a_ff = 0, b_ff = 0, k_ff = 0, out_ff = 0;
    GcdResponse rsp;
    rsp.value = 0;
    for (int cycle = 0; cycle <= P::kMaxLatency + 4; ++cycle) {
      const bool go = (cycle == 0);
      const bool equal = (a_ff == b_ff);
      // gcd_controlpath_3.sv next_state.
      std::uint8_t next_state = state;
      switch (state) {
        case kS0: next_state = go ? kS2 : kS0; break;
        case kS1: next_state = kS0; break;
        case kS2: next_state = equal ? kS1 : kS2; break;
        default: next_state = kS0; break;
      }
      // gcd_datapath_6.sv next_* (all read pre-edge registers).
      std::uint64_t n_a = a_ff, n_b = b_ff, n_k = k_ff, n_out = out_ff;
      const bool a_even = (a_ff & 1u) == 0;
      const bool b_even = (b_ff & 1u) == 0;
      switch (state) {
        case kS0:
          n_a = a; n_b = b; n_k = 0; n_out = 0;
          break;
        case kS1: {
          std::uint64_t gcd_val;
          if (a_ff == 0 && b_ff == 0) {
            gcd_val = 0;
          } else if (a_ff == 0) {
            gcd_val = (b_ff << k_ff) & lane;
          } else {
            gcd_val = (a_ff << k_ff) & lane;
          }
          n_out = gcd_val;
          break;
        }
        case kS2:
          if (a_ff != 0 && b_ff != 0) {
            if (a_even && b_even) {
              n_a = a_ff >> 1; n_b = b_ff >> 1; n_k = (k_ff + 1) & P::kKMask;
            } else if (a_even) {
              n_a = a_ff >> 1;
            } else if (b_even) {
              n_b = b_ff >> 1;
            } else if (a_ff >= b_ff) {
              n_a = (a_ff - b_ff) >> 1; n_b = b_ff;
            } else {
              n_b = (b_ff - a_ff) >> 1; n_a = a_ff;
            }
          } else if (a_ff == 0 && b_ff != 0) {
            n_a = b_ff; n_b = b_ff;
          } else if (b_ff == 0 && a_ff != 0) {
            n_b = a_ff; n_a = a_ff;
          }
          break;
        default:
          n_a = 0; n_b = 0; n_k = 0; n_out = 0;
          break;
      }
      // Register commit (non-blocking, all from pre-edge values).
      const bool next_done = (state == kS1);
      state = next_state;
      a_ff = n_a; b_ff = n_b; k_ff = n_k; out_ff = n_out;
      if (next_done) {
        rsp.value = out_ff;
        rsp.latency = cycle;
        return rsp;
      }
    }
    rsp.done = false;  // never reached for legal operands
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class GcdTop1Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<GcdRequest> req{"req"};
  sc_core::sc_fifo_out<GcdResponse> rsp{"rsp"};

  SC_HAS_PROCESS(GcdTop1Arch);
  explicit GcdTop1Arch(sc_core::sc_module_name name)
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

}  // namespace gcd_top_1
}  // namespace cbb_sc
