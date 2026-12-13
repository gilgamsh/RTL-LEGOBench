// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `adder_2d_layers`.
//
// RTL: benchmark/library/rtl/adder_2d_layers.sv
// Contract: contracts/phase_rotation_0028.json
//
// Two adder_tree_2d instances (I and Q) plus an i_enable-gated output
// register and the squared-magnitude energy slice.  REGS is set to 0 here
// so the trees are purely combinational: with registered tree levels the
// RTL's correlation flop would sample the still-undefined level-2
// registers on the first cycle, which a 2-state model cannot reproduce.
// The registered-level behaviour is covered by the adder_tree_2d pair.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "adder_2d_layers_params.h"

namespace cbb_sc {
namespace adder_2d_layers {

struct Request {
  std::uint64_t i_enable = 0;
  std::uint64_t i_data_i = 0;
  std::uint64_t i_data_q = 0;
};

struct Response {
  std::uint64_t o_data_i = 0;
  std::uint64_t o_data_q = 0;
  std::uint64_t o_energy = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t corr_i = 0;
  std::uint64_t corr_q = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_enable=" << rq.i_enable
     << "," "i_data_i=" << rq.i_data_i
     << "," "i_data_q=" << rq.i_data_q
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_data_i=" << rsp.o_data_i
     << "," "o_data_q=" << rsp.o_data_q
     << "," "o_energy=" << rsp.o_energy
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct Adder2dLayersContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t i_enable = rq.i_enable;
    const std::uint64_t i_data_i = rq.i_data_i;
    const std::uint64_t i_data_q = rq.i_data_q;
    const std::uint64_t corr_i = st.corr_i;
    const std::uint64_t corr_q = st.corr_q;
    std::uint64_t corr_i_next = corr_i;
    std::uint64_t corr_q_next = corr_q;
    std::uint64_t o_data_i = 0;
    std::uint64_t o_data_q = 0;
    std::uint64_t o_energy = 0;
    auto tree = [&](std::uint64_t data) -> std::uint64_t {
      // REGS = 0, so every adder_tree_2d level is combinational and the tree
      // has no uninitialised state.
      std::int64_t v[8];
      for (int j = 0; j < 8; ++j) {
        v[j] = sign_extend((data >> (j * P::kNbwIn)) & mask_of(P::kNbwIn), P::kNbwIn);
      }
      std::int64_t l1[4];
      for (int j = 0; j < 4; ++j) {
        l1[j] = wrap_signed(v[2 * j] + v[2 * j + 1], P::kNbwIn + 1);
      }
      const std::int64_t l2_0 = wrap_signed(l1[0] + l1[1], P::kNbwIn + 2);
      const std::int64_t l2_1 = wrap_signed(l1[2] + l1[3], P::kNbwIn + 2);
      return static_cast<std::uint64_t>(wrap_signed(l2_0 + l2_1, P::kNbwIn + 3)) &
             mask_of(P::kNbwIn + P::kNLevels);
    };

    const std::uint64_t oi = tree(i_data_i);
    const std::uint64_t oq = tree(i_data_q);

    // Output register stage, enabled by i_enable.  The tree is combinational,
    // so its pre-edge and post-edge values are identical.
    corr_i_next = (i_enable != 0) ? oi : corr_i;
    corr_q_next = (i_enable != 0) ? oq : corr_q;

    // energy = correlation_i^2 + correlation_q^2, then a mid slice is exposed.
    const std::int64_t ci = sign_extend(corr_i_next, P::kNbwAdderTreeOut);
    const std::int64_t cq = sign_extend(corr_q_next, P::kNbwAdderTreeOut);
    const std::int64_t e_i = wrap_signed(ci * ci, 2 * P::kNbwAdderTreeOut);
    const std::int64_t e_q = wrap_signed(cq * cq, 2 * P::kNbwAdderTreeOut);
    const std::uint64_t energy =
        (static_cast<std::uint64_t>(e_i) + static_cast<std::uint64_t>(e_q)) &
        mask_of(2 * P::kNbwAdderTreeOut + 1);

    o_data_i = oi;
    o_data_q = oq;
    o_energy = (energy >> (2 * P::kNbwAdderTreeOut - P::kNbwEnergy + 1)) & mask_of(P::kNbwEnergy);
    st.corr_i = corr_i_next;
    st.corr_q = corr_q_next;
    Response rsp;
    rsp.o_data_i = o_data_i;
    rsp.o_data_q = o_data_q;
    rsp.o_energy = o_energy;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class Adder2dLayersArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(Adder2dLayersArch);
  explicit Adder2dLayersArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = Adder2dLayersContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace adder_2d_layers
}  // namespace cbb_sc
