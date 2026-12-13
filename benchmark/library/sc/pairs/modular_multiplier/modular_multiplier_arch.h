// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `modular_multiplier`.
//
// RTL: benchmark/library/rtl/modular_multiplier.sv
// Contract: contracts/low_power_channel_0001.json
//
// Sequential modular multiplier (double-and-add with reduction each step).
// Synchronous active-high reset.  A zero modulus short-circuits to
// result 0 with done asserted in the same cycle as start.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "modular_multiplier_params.h"

namespace cbb_sc {
namespace modular_multiplier {

struct Request {
  std::uint64_t rst = 0;
  std::uint64_t start = 0;
  std::uint64_t A = 0;
  std::uint64_t B = 0;
  std::uint64_t mod_val = 0;
};

struct Response {
  std::uint64_t result = 0;
  std::uint64_t done = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t result = 0;
  std::uint64_t prod = 0;
  std::uint64_t a_reg = 0;
  std::uint64_t b_reg = 0;
  std::uint64_t count = 0;
  std::uint64_t busy = 0;
  std::uint64_t done = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "rst=" << rq.rst
     << "," "start=" << rq.start
     << "," "A=" << rq.A
     << "," "B=" << rq.B
     << "," "mod_val=" << rq.mod_val
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "result=" << rsp.result
     << "," "done=" << rsp.done
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct ModularMultiplierContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t rst = rq.rst;
    const std::uint64_t start = rq.start;
    const std::uint64_t A = rq.A;
    const std::uint64_t B = rq.B;
    const std::uint64_t mod_val = rq.mod_val;
    const std::uint64_t result = st.result;
    const std::uint64_t prod = st.prod;
    const std::uint64_t a_reg = st.a_reg;
    const std::uint64_t b_reg = st.b_reg;
    const std::uint64_t count = st.count;
    const std::uint64_t busy = st.busy;
    const std::uint64_t done = st.done;
    std::uint64_t result_next = result;
    std::uint64_t prod_next = prod;
    std::uint64_t a_reg_next = a_reg;
    std::uint64_t b_reg_next = b_reg;
    std::uint64_t count_next = count;
    std::uint64_t busy_next = busy;
    std::uint64_t done_next = done;
    const std::uint64_t A_v = A & mask_of(P::kWidth);
    const std::uint64_t B_v = B & mask_of(P::kWidth);
    const std::uint64_t mod_v = mod_val & mask_of(P::kWidth);
    auto add_mod = [&](std::uint64_t left, std::uint64_t right, std::uint64_t modulus) {
      // sum/wide_modulus are WIDTH+1 bits; one conditional subtract.
      std::uint64_t sum = ((left & mask_of(P::kWidth)) + (right & mask_of(P::kWidth))) &
                          mask_of(P::kWidth + 1);
      const std::uint64_t wide_mod = modulus & mask_of(P::kWidth + 1);
      if (sum >= wide_mod) sum = (sum - wide_mod) & mask_of(P::kWidth + 1);
      return sum & mask_of(P::kWidth);
    };

    if (rst != 0) {
      result_next = 0;
      prod_next = 0;
      a_reg_next = 0;
      b_reg_next = 0;
      count_next = 0;
      busy_next = 0;
      done_next = 0;
    } else if ((start != 0) && (busy == 0)) {
      if (mod_v == 0) {
        // RTL special case: a zero modulus short-circuits to result 0, done.
        result_next = 0;
        busy_next = 0;
        done_next = 1;
      } else {
        busy_next = 1;
        a_reg_next = (A_v % mod_v) & mask_of(P::kWidth);
        b_reg_next = B_v;
        prod_next = 0;
        count_next = static_cast<std::uint64_t>(P::kWidth) & mask_of(P::kCountWidth);
        done_next = 0;
      }
    } else if (busy != 0) {
      if (count > 0) {
        // Double-and-add: conditionally accumulate, then double the multiplicand.
        prod_next = ((b_reg & 1u) != 0) ? add_mod(prod, a_reg, mod_v) : prod;
        a_reg_next = add_mod(a_reg, a_reg, mod_v);
        b_reg_next = (b_reg >> 1) & mask_of(P::kWidth);
        count_next = (count - 1) & mask_of(P::kCountWidth);
      } else {
        result_next = prod;
        done_next = 1;
        busy_next = 0;
      }
    } else {
      done_next = 0;
    }
    st.result = result_next;
    st.prod = prod_next;
    st.a_reg = a_reg_next;
    st.b_reg = b_reg_next;
    st.count = count_next;
    st.busy = busy_next;
    st.done = done_next;
    Response rsp;
    rsp.result = result_next;
    rsp.done = done_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ModularMultiplierArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(ModularMultiplierArch);
  explicit ModularMultiplierArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = ModularMultiplierContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace modular_multiplier
}  // namespace cbb_sc
