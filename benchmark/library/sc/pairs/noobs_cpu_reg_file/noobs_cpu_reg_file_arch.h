// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `noobs_cpu_reg_file`.
//
// RTL: benchmark/library/rtl/noobs_cpu_defines.vh
// Contract: contracts/noobs_cpu.json
//
// Four-entry 8-bit register file with two read ports.  The read data
// registers are NOT reset (the RTL only clears reg0..reg3), so they capture
// the combinational read value on every edge including during reset.  A
// same-cycle write to the selected register is forwarded to the read port.
// The RTL's trailing `ASSERT_NO_X instance needs the defines header and
// noobs_cpu_asserts.v, so both are listed in `rtl`.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_reg_file_params.h"

namespace cbb_sc {
namespace noobs_cpu_reg_file {

struct Request {
  std::uint64_t reset_ = 0;
  std::uint64_t rd_sel_0 = 0;
  std::uint64_t rd_en_0 = 0;
  std::uint64_t rd_sel_1 = 0;
  std::uint64_t rd_en_1 = 0;
  std::uint64_t wr_sel = 0;
  std::uint64_t wr_en = 0;
  std::uint64_t wr_data = 0;
};

struct Response {
  std::uint64_t reg0 = 0;
  std::uint64_t reg1 = 0;
  std::uint64_t reg2 = 0;
  std::uint64_t reg3 = 0;
  std::uint64_t rd_data_0 = 0;
  std::uint64_t rd_data_1 = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t reg0 = 0;
  std::uint64_t reg1 = 0;
  std::uint64_t reg2 = 0;
  std::uint64_t reg3 = 0;
  std::uint64_t rd_data_0 = 0;
  std::uint64_t rd_data_1 = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "reset_=" << rq.reset_
     << "," "rd_sel_0=" << rq.rd_sel_0
     << "," "rd_en_0=" << rq.rd_en_0
     << "," "rd_sel_1=" << rq.rd_sel_1
     << "," "rd_en_1=" << rq.rd_en_1
     << "," "wr_sel=" << rq.wr_sel
     << "," "wr_en=" << rq.wr_en
     << "," "wr_data=" << rq.wr_data
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "reg0=" << rsp.reg0
     << "," "reg1=" << rsp.reg1
     << "," "reg2=" << rsp.reg2
     << "," "reg3=" << rsp.reg3
     << "," "rd_data_0=" << rsp.rd_data_0
     << "," "rd_data_1=" << rsp.rd_data_1
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct RegFileContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t reset_ = rq.reset_;
    const std::uint64_t rd_sel_0 = rq.rd_sel_0;
    const std::uint64_t rd_en_0 = rq.rd_en_0;
    const std::uint64_t rd_sel_1 = rq.rd_sel_1;
    const std::uint64_t rd_en_1 = rq.rd_en_1;
    const std::uint64_t wr_sel = rq.wr_sel;
    const std::uint64_t wr_en = rq.wr_en;
    const std::uint64_t wr_data = rq.wr_data;
    const std::uint64_t reg0 = st.reg0;
    const std::uint64_t reg1 = st.reg1;
    const std::uint64_t reg2 = st.reg2;
    const std::uint64_t reg3 = st.reg3;
    const std::uint64_t rd_data_0 = st.rd_data_0;
    const std::uint64_t rd_data_1 = st.rd_data_1;
    std::uint64_t reg0_next = reg0;
    std::uint64_t reg1_next = reg1;
    std::uint64_t reg2_next = reg2;
    std::uint64_t reg3_next = reg3;
    std::uint64_t rd_data_0_next = rd_data_0;
    std::uint64_t rd_data_1_next = rd_data_1;
    const std::uint64_t regs[4] = {reg0, reg1, reg2, reg3};

    // ---- combinational read ports.  A same-cycle read/write of the same
    // register forwards wr_data (RAW hazard avoidance).
    auto read_port = [&](std::uint64_t sel, std::uint64_t en) -> std::uint64_t {
      if ((en != 0) && (wr_en != 0) && (sel == wr_sel)) {
        return wr_data & mask_of(P::kRegWidth);
      }
      if (en != 0) {
        // casez(sel) over 3-bit constants; sel is 2 bits, so 0..3 all match.
        return regs[sel & 3u] & mask_of(P::kRegWidth);
      }
      return 0;
    };
    const std::uint64_t rd0_nx = read_port(rd_sel_0, rd_en_0);
    const std::uint64_t rd1_nx = read_port(rd_sel_1, rd_en_1);

    // ---- sequential
    if (reset_ == 0) {
      reg0_next = 0; reg1_next = 0; reg2_next = 0; reg3_next = 0;
    } else if (wr_en != 0) {
      reg0_next = reg0; reg1_next = reg1; reg2_next = reg2; reg3_next = reg3;
      switch (wr_sel & 3u) {
        case 0: reg0_next = wr_data & mask_of(P::kRegWidth); break;
        case 1: reg1_next = wr_data & mask_of(P::kRegWidth); break;
        case 2: reg2_next = wr_data & mask_of(P::kRegWidth); break;
        case 3: reg3_next = wr_data & mask_of(P::kRegWidth); break;
        default: break;
      }
    }
    // The read data registers have no reset: they always capture *_next.
    rd_data_0_next = rd0_nx;
    rd_data_1_next = rd1_nx;
    st.reg0 = reg0_next;
    st.reg1 = reg1_next;
    st.reg2 = reg2_next;
    st.reg3 = reg3_next;
    st.rd_data_0 = rd_data_0_next;
    st.rd_data_1 = rd_data_1_next;
    Response rsp;
    rsp.reg0 = reg0_next;
    rsp.reg1 = reg1_next;
    rsp.reg2 = reg2_next;
    rsp.reg3 = reg3_next;
    rsp.rd_data_0 = rd_data_0_next;
    rsp.rd_data_1 = rd_data_1_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RegFileArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(RegFileArch);
  explicit RegFileArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = RegFileContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace noobs_cpu_reg_file
}  // namespace cbb_sc
