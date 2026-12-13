// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `gcd_datapath_6`.
//
// RTL:      benchmark/library/rtl/gcd_datapath_6.sv
// Contract: benchmark/library/contracts/gcd_0007.json
//
// Architecture-level companion: the contract view of this datapath is the
// binary-GCD register update (common factors of two accumulated in k_ff, the
// reduced pair kept in A_ff/B_ff) plus the combinational `equal` flag.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "gcd_datapath_6_params.h"

namespace cbb_sc {
namespace gcd_datapath_6 {

struct DpRequest {
  std::uint8_t state = kS0;
  std::uint64_t a = 0;
  std::uint64_t b = 0;
};

struct DpResponse {
  bool equal = false;
  std::uint64_t out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DpRequest& request) {
  return os << "DpRequest{state=" << static_cast<int>(request.state)
            << ",a=" << request.a << ",b=" << request.b << "}";
}

inline std::ostream& operator<<(std::ostream& os, const DpResponse& response) {
  return os << "DpResponse{equal=" << response.equal << ",out=" << response.out
            << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct Datapath6ContractView {
  // Untimed, stateful step view: one architectural transaction = one edge.
  struct StepView {
    std::uint64_t a_ff = 0;
    std::uint64_t b_ff = 0;
    std::uint64_t k_ff = 0;
    std::uint64_t out_ff = 0;

    void reset() {
      a_ff = 0;
      b_ff = 0;
      k_ff = 0;
      out_ff = 0;
    }

    DpResponse step(bool rst, std::uint8_t state, std::uint64_t a,
                    std::uint64_t b) {
      a &= P::kMask;
      b &= P::kMask;
      if (rst) {
        reset();
      } else {
        std::uint64_t n_a = a_ff, n_b = b_ff, n_k = k_ff, n_out = out_ff;
        const bool a_even = (a_ff & 1u) == 0;
        const bool b_even = (b_ff & 1u) == 0;
        switch (state) {
          case kS0:
            n_a = a;
            n_b = b;
            n_k = 0;
            n_out = 0;
            break;
          case kS1: {
            std::uint64_t gcd_val;
            if (a_ff == 0 && b_ff == 0) {
              gcd_val = 0;
            } else if (a_ff == 0) {
              gcd_val = (b_ff << k_ff) & P::kMask;
            } else {
              gcd_val = (a_ff << k_ff) & P::kMask;
            }
            n_out = gcd_val;
            break;
          }
          case kS2:
            if (a_ff != 0 && b_ff != 0) {
              if (a_even && b_even) {
                n_a = a_ff >> 1;
                n_b = b_ff >> 1;
                n_k = (k_ff + 1) & P::kKMask;
              } else if (a_even) {
                n_a = a_ff >> 1;
              } else if (b_even) {
                n_b = b_ff >> 1;
              } else if (a_ff >= b_ff) {
                n_a = (a_ff - b_ff) >> 1;
                n_b = b_ff;
              } else {
                n_b = (b_ff - a_ff) >> 1;
                n_a = a_ff;
              }
            } else if (a_ff == 0 && b_ff != 0) {
              n_a = b_ff;
              n_b = b_ff;
            } else if (b_ff == 0 && a_ff != 0) {
              n_b = a_ff;
              n_a = a_ff;
            }
            break;
          default:
            n_a = 0;
            n_b = 0;
            n_k = 0;
            n_out = 0;
            break;
        }
        a_ff = n_a;
        b_ff = n_b;
        k_ff = n_k;
        out_ff = n_out;
      }
      // The combinational flag seen after the edge is re-evaluated from the
      // post-edge registers, which is what the co-simulation samples.
      DpResponse rsp;
      rsp.equal = (a_ff == b_ff);
      rsp.out = out_ff;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class GcdDatapath6Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<DpRequest> req{"req"};
  sc_core::sc_fifo_out<DpResponse> rsp{"rsp"};

  SC_HAS_PROCESS(GcdDatapath6Arch);
  explicit GcdDatapath6Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename Datapath6ContractView<P>::StepView view;
    while (true) {
      const DpRequest request = req.read();
      const DpResponse response =
          view.step(false, request.state, request.a, request.b);
      wait(sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace gcd_datapath_6
}  // namespace cbb_sc
