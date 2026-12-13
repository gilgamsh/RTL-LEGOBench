// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `adder_tree_2d`.
//
// RTL: benchmark/library/rtl/adder_tree_2d.sv
// Contract: contracts/phase_rotation_0028.json
//
// Two-dimensional adder tree.  REGS selects which tree levels are
// registered: with REGS = 8'b00000101 levels 0 and 2 are flops and levels
// 1 and 3 are combinational, so the latency is two clocks.  NS_IN is set
// to 8 (a power of two) so every node is a two-input sum and the packed
// stimulus word can carry the whole input vector.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "adder_tree_2d_params.h"

namespace cbb_sc {
namespace adder_tree_2d {

struct Request {
  std::uint64_t i_data = 0;
};

struct Response {
  std::uint64_t o_data = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t n0_0 = 0;
  std::uint64_t n0_1 = 0;
  std::uint64_t n0_2 = 0;
  std::uint64_t n0_3 = 0;
  std::uint64_t n0_4 = 0;
  std::uint64_t n0_5 = 0;
  std::uint64_t n0_6 = 0;
  std::uint64_t n0_7 = 0;
  std::uint64_t n2_0 = 0;
  std::uint64_t n2_1 = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_data=" << rq.i_data
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_data=" << rsp.o_data
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct AdderTree2dContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t i_data = rq.i_data;
    const std::uint64_t n0_0 = st.n0_0;
    const std::uint64_t n0_1 = st.n0_1;
    const std::uint64_t n0_2 = st.n0_2;
    const std::uint64_t n0_3 = st.n0_3;
    const std::uint64_t n0_4 = st.n0_4;
    const std::uint64_t n0_5 = st.n0_5;
    const std::uint64_t n0_6 = st.n0_6;
    const std::uint64_t n0_7 = st.n0_7;
    const std::uint64_t n2_0 = st.n2_0;
    const std::uint64_t n2_1 = st.n2_1;
    std::uint64_t n0_0_next = n0_0;
    std::uint64_t n0_1_next = n0_1;
    std::uint64_t n0_2_next = n0_2;
    std::uint64_t n0_3_next = n0_3;
    std::uint64_t n0_4_next = n0_4;
    std::uint64_t n0_5_next = n0_5;
    std::uint64_t n0_6_next = n0_6;
    std::uint64_t n0_7_next = n0_7;
    std::uint64_t n2_0_next = n2_0;
    std::uint64_t n2_1_next = n2_1;
    std::uint64_t o_data = 0;
    const std::int64_t l0[8] = {sign_extend(n0_0, P::kNbwIn), sign_extend(n0_1, P::kNbwIn),
                                sign_extend(n0_2, P::kNbwIn), sign_extend(n0_3, P::kNbwIn),
                                sign_extend(n0_4, P::kNbwIn), sign_extend(n0_5, P::kNbwIn),
                                sign_extend(n0_6, P::kNbwIn), sign_extend(n0_7, P::kNbwIn)};
    const std::int64_t l2[2] = {sign_extend(n2_0, P::kNbwIn + 2), sign_extend(n2_1, P::kNbwIn + 2)};

    // Level 0 inputs, unpacked from the packed i_data vector.
    std::int64_t in0[8];
    for (int j = 0; j < 8; ++j) {
      in0[j] = sign_extend((i_data >> (j * P::kNbwIn)) & mask_of(P::kNbwIn), P::kNbwIn);
    }
    // Level 0 is registered (REGS[0] = 1).
    n0_0_next = static_cast<std::uint64_t>(in0[0]) & mask_of(P::kNbwIn);
    n0_1_next = static_cast<std::uint64_t>(in0[1]) & mask_of(P::kNbwIn);
    n0_2_next = static_cast<std::uint64_t>(in0[2]) & mask_of(P::kNbwIn);
    n0_3_next = static_cast<std::uint64_t>(in0[3]) & mask_of(P::kNbwIn);
    n0_4_next = static_cast<std::uint64_t>(in0[4]) & mask_of(P::kNbwIn);
    n0_5_next = static_cast<std::uint64_t>(in0[5]) & mask_of(P::kNbwIn);
    n0_6_next = static_cast<std::uint64_t>(in0[6]) & mask_of(P::kNbwIn);
    n0_7_next = static_cast<std::uint64_t>(in0[7]) & mask_of(P::kNbwIn);

    // Level 1 is combinational (REGS[1] = 0) and reads the pre-edge level-0
    // registers.  With NS_IN = 8 every node is a two-input sum.
    std::int64_t l1[4];
    for (int j = 0; j < 4; ++j) {
      l1[j] = wrap_signed(l0[2 * j] + l0[2 * j + 1], P::kNbwIn + 1);
    }
    // Level 2 is registered (REGS[2] = 1).
    const std::int64_t l2_0_nx = wrap_signed(l1[0] + l1[1], P::kNbwIn + 2);
    const std::int64_t l2_1_nx = wrap_signed(l1[2] + l1[3], P::kNbwIn + 2);
    n2_0_next = static_cast<std::uint64_t>(l2_0_nx) & mask_of(P::kNbwIn + 2);
    n2_1_next = static_cast<std::uint64_t>(l2_1_nx) & mask_of(P::kNbwIn + 2);
    (void)l2;

    // Level 3 is combinational and reads the POST-edge level-2 registers, so
    // o_data is a continuous assign of the final adder.
    o_data = static_cast<std::uint64_t>(wrap_signed(l2_0_nx + l2_1_nx, P::kNbwIn + 3)) &
             mask_of(P::kNbwIn + P::kNLevels);
    st.n0_0 = n0_0_next;
    st.n0_1 = n0_1_next;
    st.n0_2 = n0_2_next;
    st.n0_3 = n0_3_next;
    st.n0_4 = n0_4_next;
    st.n0_5 = n0_5_next;
    st.n0_6 = n0_6_next;
    st.n0_7 = n0_7_next;
    st.n2_0 = n2_0_next;
    st.n2_1 = n2_1_next;
    Response rsp;
    rsp.o_data = o_data;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class AdderTree2dArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(AdderTree2dArch);
  explicit AdderTree2dArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = AdderTree2dContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace adder_tree_2d
}  // namespace cbb_sc
