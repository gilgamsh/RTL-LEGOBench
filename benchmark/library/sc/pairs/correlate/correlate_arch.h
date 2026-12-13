// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `correlate`.
//
// RTL: benchmark/library/rtl/correlate.sv
// Contract: contracts/phase_rotation_0028.json
//
// Rotates each I/Q sample by +/-45 degrees according to the conjugate
// sequence bits, then truncates every term to NBW_ADDER_TREE_IN bits.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "correlate_params.h"

namespace cbb_sc {
namespace correlate {

struct Request {
  std::uint64_t i_data_i = 0;
  std::uint64_t i_data_q = 0;
  std::uint64_t i_conj_seq_i = 0;
  std::uint64_t i_conj_seq_q = 0;
};

struct Response {
  std::uint64_t o_sum_i = 0;
  std::uint64_t o_sum_q = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_data_i=" << rq.i_data_i
     << "," "i_data_q=" << rq.i_data_q
     << "," "i_conj_seq_i=" << rq.i_conj_seq_i
     << "," "i_conj_seq_q=" << rq.i_conj_seq_q
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_sum_i=" << rsp.o_sum_i
     << "," "o_sum_q=" << rsp.o_sum_q
     << "}";
  return os;
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct CorrelateContractView {
  static Response apply(const Request& rq) {
    const std::uint64_t i_data_i = rq.i_data_i;
    const std::uint64_t i_data_q = rq.i_data_q;
    const std::uint64_t i_conj_seq_i = rq.i_conj_seq_i;
    const std::uint64_t i_conj_seq_q = rq.i_conj_seq_q;
    std::uint64_t o_sum_i = 0;
    std::uint64_t o_sum_q = 0;
    for (int i = 0; i < P::kNsDataIn; ++i) {
      const int off = i * P::kNbwDataIn;
      const std::uint64_t ei = (off >= 64) ? 0 : ((i_data_i >> off) & mask_of(P::kNbwDataIn));
      const std::uint64_t eq = (off >= 64) ? 0 : ((i_data_q >> off) & mask_of(P::kNbwDataIn));
      const std::int64_t di = sign_extend(ei, P::kNbwDataIn);
      const std::int64_t dq = sign_extend(eq, P::kNbwDataIn);
      const std::int64_t add = wrap_signed(di + dq, P::kNbwDataIn + 1);
      const std::int64_t sub = wrap_signed(di - dq, P::kNbwDataIn + 1);
      const int si = static_cast<int>((i_conj_seq_i >> i) & 1u);
      const int sq = static_cast<int>((i_conj_seq_q >> i) & 1u);
      std::int64_t sum_i = 0;
      std::int64_t sum_q = 0;
      // sum_i/sum_q are only NBW_ADDER_TREE_IN bits wide in the RTL, so every
      // term is truncated to that width.
      switch ((si << 1) | sq) {
        case 0b00: sum_i = sub;  sum_q = add;  break;
        case 0b01: sum_i = add;  sum_q = -sub; break;
        case 0b10: sum_i = -add; sum_q = sub;  break;
        default:   sum_i = -sub; sum_q = -add; break;
      }
      o_sum_i |= (static_cast<std::uint64_t>(wrap_signed(sum_i, P::kNbwAdderTreeIn)) &
                  mask_of(P::kNbwAdderTreeIn)) << (i * P::kNbwAdderTreeIn);
      o_sum_q |= (static_cast<std::uint64_t>(wrap_signed(sum_q, P::kNbwAdderTreeIn)) &
                  mask_of(P::kNbwAdderTreeIn)) << (i * P::kNbwAdderTreeIn);
    }
    Response rsp;
    rsp.o_sum_i = o_sum_i;
    rsp.o_sum_q = o_sum_q;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class CorrelateArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // Combinational leaf: no clock cycles are consumed.
  static constexpr int kLatencyCycles = 0;

  SC_HAS_PROCESS(CorrelateArch);
  explicit CorrelateArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const Request rq = req.read();
      rsp.write(CorrelateContractView<P>::apply(rq));
    }
  }
};

}  // namespace correlate
}  // namespace cbb_sc
