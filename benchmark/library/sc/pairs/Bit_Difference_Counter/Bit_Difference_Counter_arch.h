// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `Bit_Difference_Counter`.
//
// RTL: benchmark/library/rtl/Bit_Difference_Counter.sv
// Contract: none (no contract JSON for this module)
//
// Hamming distance of two BIT_WIDTH vectors.  The accumulate register is
// COUNT_WIDTH bits wide, so the RTL wraps the count modulo 2^COUNT_WIDTH.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "Bit_Difference_Counter_params.h"

namespace cbb_sc {
namespace Bit_Difference_Counter {

struct Request {
  std::uint64_t input_A = 0;
  std::uint64_t input_B = 0;
};

struct Response {
  std::uint64_t bit_difference_count = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "input_A=" << rq.input_A
     << "," "input_B=" << rq.input_B
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "bit_difference_count=" << rsp.bit_difference_count
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct BitDifferenceCounterContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t input_A = rq.input_A;
    const std::uint64_t input_B = rq.input_B;
    std::uint64_t bit_difference_count = 0;
    const std::uint64_t a = input_A & mask_of(P::kBitWidth);
    const std::uint64_t b = input_B & mask_of(P::kBitWidth);
    const std::uint64_t different_bits = (a ^ b) & mask_of(P::kBitWidth);
    // The RTL accumulates into a COUNT_WIDTH-wide register, so a Hamming
    // distance above 2^COUNT_WIDTH-1 wraps (for BIT_WIDTH = 3 the count is
    // taken modulo 4).
    int count = 0;
    for (int i = 0; i < P::kBitWidth; ++i) {
      count += static_cast<int>((different_bits >> i) & 1u);
    }
    bit_difference_count = static_cast<std::uint64_t>(count) & mask_of(P::kCountWidth);
    Response rsp;
    rsp.bit_difference_count = bit_difference_count;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class BitDifferenceCounterArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(BitDifferenceCounterArch);
  explicit BitDifferenceCounterArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(BitDifferenceCounterContractView<P>::apply(rq));
    }
  }
};

}  // namespace Bit_Difference_Counter
}  // namespace cbb_sc
