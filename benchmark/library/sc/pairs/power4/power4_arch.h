// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `power4`.
//
// RTL: benchmark/library/rtl/power4.sv
// Contract: contracts/phase_rotation_0010.json
//
// Fourth power of each I/Q component, registered.  The RTL declares
// data_i2 as NBW_SQUARE = 2*NBW_IN bits, so the intermediate square is
// truncated before being squared again.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "power4_params.h"

namespace cbb_sc {
namespace power4 {

struct Request {
  std::uint64_t rst_async_n = 0;
  std::uint64_t i_data_i = 0;
  std::uint64_t i_data_q = 0;
};

struct Response {
  std::uint64_t o_data_i = 0;
  std::uint64_t o_data_q = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t o_data_i_reg = 0;
  std::uint64_t o_data_q_reg = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "rst_async_n=" << rq.rst_async_n
     << "," "i_data_i=" << rq.i_data_i
     << "," "i_data_q=" << rq.i_data_q
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_data_i=" << rsp.o_data_i
     << "," "o_data_q=" << rsp.o_data_q
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct Power4ContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t rst_async_n = rq.rst_async_n;
    const std::uint64_t i_data_i = rq.i_data_i;
    const std::uint64_t i_data_q = rq.i_data_q;
    const std::uint64_t o_data_i_reg = st.o_data_i_reg;
    const std::uint64_t o_data_q_reg = st.o_data_q_reg;
    std::uint64_t o_data_i_reg_next = o_data_i_reg;
    std::uint64_t o_data_q_reg_next = o_data_q_reg;
    std::uint64_t o_data_i = 0;
    std::uint64_t o_data_q = 0;
    if (rst_async_n == 0) {
      o_data_i_reg_next = 0;
      o_data_q_reg_next = 0;
    } else {
      const std::int64_t di = sign_extend(i_data_i, P::kNbwIn);
      const std::int64_t dq = sign_extend(i_data_q, P::kNbwIn);
      // NBW_SQUARE == 2*NBW_IN, so the square itself is truncated to that
      // width before the second square (RTL quirk, NBW_FOURTH would fit).
      const std::int64_t di2 = wrap_signed(di * di, P::kNbwSquare);
      const std::int64_t dq2 = wrap_signed(dq * dq, P::kNbwSquare);
      o_data_i_reg_next = static_cast<std::uint64_t>(wrap_signed(di2 * di2, P::kNbwFourth)) &
                          mask_of(P::kNbwOut);
      o_data_q_reg_next = static_cast<std::uint64_t>(wrap_signed(dq2 * dq2, P::kNbwFourth)) &
                          mask_of(P::kNbwOut);
    }
    o_data_i = o_data_i_reg_next;
    o_data_q = o_data_q_reg_next;
    st.o_data_i_reg = o_data_i_reg_next;
    st.o_data_q_reg = o_data_q_reg_next;
    Response rsp;
    rsp.o_data_i = o_data_i;
    rsp.o_data_q = o_data_q;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class Power4Arch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(Power4Arch);
  explicit Power4Arch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = Power4ContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace power4
}  // namespace cbb_sc
