// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `low_power_ctrl`.
//
// RTL: benchmark/library/rtl/low_power_ctrl.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "low_power_ctrl_params.h"

namespace cbb_sc {
namespace low_power_ctrl {

template <typename P = Params>
class LowPowerCtrlCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> if_wakeup_i{"if_wakeup_i"};
  sc_core::sc_in<std::uint64_t> wr_fifo_full{"wr_fifo_full"};
  sc_core::sc_in<std::uint64_t> wr_fifo_empty{"wr_fifo_empty"};
  sc_core::sc_in<std::uint64_t> wr_valid_i{"wr_valid_i"};
  sc_core::sc_in<std::uint64_t> rd_valid_i{"rd_valid_i"};
  sc_core::sc_in<std::uint64_t> wr_done_i{"wr_done_i"};
  sc_core::sc_in<std::uint64_t> qreqn_i{"qreqn_i"};
  sc_core::sc_out<std::uint64_t> wr_flush_o{"wr_flush_o"};
  sc_core::sc_out<std::uint64_t> qacceptn_o{"qacceptn_o"};
  sc_core::sc_out<std::uint64_t> qactive_o{"qactive_o"};
  sc_core::sc_out<std::uint64_t> wr_fifo_push{"wr_fifo_push"};
  sc_core::sc_out<std::uint64_t> wr_fifo_pop{"wr_fifo_pop"};

  SC_HAS_PROCESS(LowPowerCtrlCycle);
  explicit LowPowerCtrlCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void eval() {
    const std::uint64_t reset = this->reset.read() ? 1u : 0u;
    const std::uint64_t if_wakeup_i = this->if_wakeup_i.read();
    const std::uint64_t wr_fifo_full = this->wr_fifo_full.read();
    const std::uint64_t wr_fifo_empty = this->wr_fifo_empty.read();
    const std::uint64_t wr_valid_i = this->wr_valid_i.read();
    const std::uint64_t rd_valid_i = this->rd_valid_i.read();
    const std::uint64_t wr_done_i = this->wr_done_i.read();
    const std::uint64_t qreqn_i = this->qreqn_i.read();
    const std::uint64_t state_q = state_q_;
    const std::uint64_t qactive_q = qactive_q_;
    const std::uint64_t qacceptn_q = qacceptn_q_;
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
    state_q_ = state_q_next;
    qactive_q_ = qactive_q_next;
    qacceptn_q_ = qacceptn_q_next;
    this->wr_flush_o.write(wr_flush_o);
    this->qacceptn_o.write(qacceptn_o);
    this->qactive_o.write(qactive_o);
    this->wr_fifo_push.write(wr_fifo_push);
    this->wr_fifo_pop.write(wr_fifo_pop);
  }

  std::uint64_t state_q_ = 0;
  std::uint64_t qactive_q_ = 0;
  std::uint64_t qacceptn_q_ = 1;
};

}  // namespace low_power_ctrl
}  // namespace cbb_sc
