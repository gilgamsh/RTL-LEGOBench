// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `Data_Reduction`.
//
// RTL: benchmark/library/rtl/Data_Reduction.sv
// Contract: none (no contract JSON for this module)
//
// Instantiates Bitwise_Reduction (DATA_WIDTH instances, one per output bit).
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "Data_Reduction_params.h"

namespace cbb_sc {
namespace Data_Reduction {

struct Request {
  std::uint64_t data_in = 0;
};

struct Response {
  std::uint64_t reduced_data_out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "data_in=" << rq.data_in
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "reduced_data_out=" << rsp.reduced_data_out
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct DataReductionContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t data_in = rq.data_in;
    std::uint64_t reduced_data_out = 0;
    const std::uint64_t bits = data_in & mask_of(P::kTotalInputWidth);
    // One Bitwise_Reduction instance per output bit; it reduces bit `b` of every
    // DATA_WIDTH-wide element, with element 0 as the accumulator seed.
    for (int b = 0; b < P::kDataWidth; ++b) {
      int acc = 0;
      for (int d = 0; d < P::kDataCount; ++d) {
        const int bit = static_cast<int>((bits >> (d * P::kDataWidth + b)) & 1u);
        if (d == 0) {
          acc = bit;
          continue;
        }
        switch (P::kReductionOp & 7) {
          case 0: case 3: acc &= bit; break;
          case 1: case 4: acc |= bit; break;
          case 2: case 5: acc ^= bit; break;
          default: acc &= bit; break;
        }
      }
      switch (P::kReductionOp & 7) {
        case 3: case 4: case 5: acc = acc ? 0 : 1; break;
        default: break;
      }
      reduced_data_out |= static_cast<std::uint64_t>(acc & 1) << b;
    }
    Response rsp;
    rsp.reduced_data_out = reduced_data_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class DataReductionArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(DataReductionArch);
  explicit DataReductionArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(DataReductionContractView<P>::apply(rq));
    }
  }
};

}  // namespace Data_Reduction
}  // namespace cbb_sc
