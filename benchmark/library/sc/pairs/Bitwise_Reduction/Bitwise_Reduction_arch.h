// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `Bitwise_Reduction`.
//
// RTL: benchmark/library/rtl/Bitwise_Reduction.sv
// No contract JSON exists for this module; the RTL is the source of truth.
//
// Architecture-level companion: the module is a purely combinational reduction
// leaf, so M_A and M_P compute the same function; only the M_P port surface
// (clk-less combinational SC_METHOD) differs.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "Bitwise_Reduction_params.h"

namespace cbb_sc {
namespace Bitwise_Reduction {

struct Request {
  std::uint64_t input_bits = 0;
};

struct Response {
  std::uint64_t reduced_bit = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  return os << "Request{input_bits=0x" << std::hex << rq.input_bits << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  return os << "Response{reduced_bit=" << rsp.reduced_bit << "}";
}

// Contract-level functional view, usable without a simulation kernel.
//
// RTL quirks modelled here:
//   * the accumulator starts at input_bits[0] and the loop runs i = 1 .. N-1,
//     so BIT_COUNT == 1 never enters the case statement at all;
//   * NAND/NOR/XNOR invert only the final accumulator, not each step.
template <typename P = Params>
struct BitwiseReductionContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t bits = rq.input_bits & mask_of(P::kBitCount);
    int acc = static_cast<int>(bits & 1u);
    for (int i = 1; i < P::kBitCount; ++i) {
      const int bit = static_cast<int>((bits >> i) & 1u);
      switch (P::kReductionOp & 7) {
        case 0:  // AND
        case 3:  // NAND
          acc &= bit;
          break;
        case 1:  // OR
        case 4:  // NOR
          acc |= bit;
          break;
        case 2:  // XOR
        case 5:  // XNOR
          acc ^= bit;
          break;
        default:  // RTL default arm behaves like AND
          acc &= bit;
          break;
      }
    }
    switch (P::kReductionOp & 7) {
      case 3:  // NAND
      case 4:  // NOR
      case 5:  // XNOR
        acc = acc ? 0 : 1;
        break;
      default:
        break;
    }
    Response rsp;
    rsp.reduced_bit = static_cast<std::uint64_t>(acc) & 1u;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class BitwiseReductionArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(BitwiseReductionArch);
  explicit BitwiseReductionArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(BitwiseReductionContractView<P>::apply(rq));
    }
  }
};

}  // namespace Bitwise_Reduction
}  // namespace cbb_sc
