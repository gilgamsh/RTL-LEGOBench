// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `low_power_ctrl`.
//
// RTL: benchmark/library/rtl/low_power_ctrl.sv
// Contract: contracts/low_power_channel_0001.json
//
// Q-channel low-power controller.  Asynchronous active-high reset.
// wr_fifo_push/pop and qactive_o are combinational, wr_flush_o is a
// combinational function of the state register, and qacceptn_q is only
// captured while the FSM sits in ST_Q_REQUEST or ST_Q_EXIT.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "low_power_ctrl_params.h"

namespace cbb_sc {
namespace low_power_ctrl {

struct Request {
  std::uint64_t reset = 0;
  std::uint64_t if_wakeup_i = 0;
  std::uint64_t wr_fifo_full = 0;
  std::uint64_t wr_fifo_empty = 0;
  std::uint64_t wr_valid_i = 0;
  std::uint64_t rd_valid_i = 0;
  std::uint64_t wr_done_i = 0;
  std::uint64_t qreqn_i = 0;
};

struct Response {
  std::uint64_t wr_flush_o = 0;
  std::uint64_t qacceptn_o = 0;
  std::uint64_t qactive_o = 0;
  std::uint64_t wr_fifo_push = 0;
  std::uint64_t wr_fifo_pop = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t state_q = 0;
  std::uint64_t qactive_q = 0;
  std::uint64_t qacceptn_q = 1;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "reset=" << rq.reset
     << "," "if_wakeup_i=" << rq.if_wakeup_i
     << "," "wr_fifo_full=" << rq.wr_fifo_full
     << "," "wr_fifo_empty=" << rq.wr_fifo_empty
     << "," "wr_valid_i=" << rq.wr_valid_i
     << "," "rd_valid_i=" << rq.rd_valid_i
     << "," "wr_done_i=" << rq.wr_done_i
     << "," "qreqn_i=" << rq.qreqn_i
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "wr_flush_o=" << rsp.wr_flush_o
     << "," "qacceptn_o=" << rsp.qacceptn_o
     << "," "qactive_o=" << rsp.qactive_o
     << "," "wr_fifo_push=" << rsp.wr_fifo_push
     << "," "wr_fifo_pop=" << rsp.wr_fifo_pop
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct LowPowerCtrlContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t reset = rq.reset;
    const std::uint64_t if_wakeup_i = rq.if_wakeup_i;
    const std::uint64_t wr_fifo_full = rq.wr_fifo_full;
    const std::uint64_t wr_fifo_empty = rq.wr_fifo_empty;
    const std::uint64_t wr_valid_i = rq.wr_valid_i;
    const std::uint64_t rd_valid_i = rq.rd_valid_i;
    const std::uint64_t wr_done_i = rq.wr_done_i;
    const std::uint64_t qreqn_i = rq.qreqn_i;
    const std::uint64_t state_q = st.state_q;
    const std::uint64_t qactive_q = st.qactive_q;
    const std::uint64_t qacceptn_q = st.qacceptn_q;
    std::uint64_t state_q_next = state_q;
    std::uint64_t qactive_q_next = qactive_q;
    std::uint64_t qacceptn_q_next = qacceptn_q;
    std::uint64_t wr_flush_o = 0;
    std::uint64_t qacceptn_o = 0;
    std::uint64_t qactive_o = 0;
    std::uint64_t wr_fifo_push = 0;
    std::uint64_t wr_fifo_pop = 0;
    const std::uint64_t st_v = state_q & 3u;

    // ---- combinational: next state (ST_Q_RUN=0, REQUEST=1, STOPPED=2, EXIT=3)
    int nxt_state = static_cast<int>(st_v);
    switch (st_v) {
      case 0: if (qreqn_i == 0) nxt_state = 1; break;
      case 1: if (qacceptn_q == 0) nxt_state = 2; break;
      case 2: if (qreqn_i != 0) nxt_state = 3; break;
      case 3: if (qacceptn_q != 0) nxt_state = 0; break;
      default: break;
    }
    const std::uint64_t nxt_qactive =
        ((wr_fifo_empty == 0) || (wr_valid_i != 0) || (rd_valid_i != 0)) ? 1u : 0u;
    const std::uint64_t nxt_qaccept =
        ((wr_done_i != 0) && (wr_fifo_empty != 0) && (qreqn_i == 0)) ? 1u : 0u;
    const std::uint64_t nxt_qacceptn = (nxt_qaccept == 0) ? 1u : 0u;
    // qacceptn is only captured in ST_Q_REQUEST or ST_Q_EXIT.
    const std::uint64_t qacceptn_en = ((st_v == 1) || (st_v == 3)) ? 1u : 0u;

    if (reset != 0) {
      state_q_next = 0;
      qactive_q_next = 0;
      qacceptn_q_next = 1;
    } else {
      state_q_next = static_cast<std::uint64_t>(nxt_state) & 3u;
      qactive_q_next = nxt_qactive;
      qacceptn_q_next = (qacceptn_en != 0) ? nxt_qacceptn : qacceptn_q;
    }

    // ---- continuous assigns of the POST-edge registers
    wr_fifo_push = ((wr_valid_i != 0) && (wr_fifo_full == 0)) ? 1u : 0u;
    wr_fifo_pop = ((rd_valid_i != 0) && (wr_fifo_empty == 0)) ? 1u : 0u;
    qactive_o = ((qactive_q_next != 0) || (if_wakeup_i != 0)) ? 1u : 0u;
    qacceptn_o = qacceptn_q_next;
    // wr_flush_o is combinational on the state register, i.e. the post-edge state.
    wr_flush_o = ((state_q_next == 1) && (wr_done_i == 0)) ? 1u : 0u;
    st.state_q = state_q_next;
    st.qactive_q = qactive_q_next;
    st.qacceptn_q = qacceptn_q_next;
    Response rsp;
    rsp.wr_flush_o = wr_flush_o;
    rsp.qacceptn_o = qacceptn_o;
    rsp.qactive_o = qactive_o;
    rsp.wr_fifo_push = wr_fifo_push;
    rsp.wr_fifo_pop = wr_fifo_pop;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class LowPowerCtrlArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(LowPowerCtrlArch);
  explicit LowPowerCtrlArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = LowPowerCtrlContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace low_power_ctrl
}  // namespace cbb_sc
