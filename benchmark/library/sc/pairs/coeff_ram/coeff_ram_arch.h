// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `coeff_ram`.
//
// RTL: benchmark/library/rtl/coeff_ram.sv
// Contract: contracts/poly_decimator_0001.json
//
// Synchronous read of the deterministic default coefficient table
// (coefficient i equals i + 1).  There is no reset in the RTL.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "coeff_ram_params.h"

namespace cbb_sc {
namespace coeff_ram {

struct Request {
  std::uint64_t addr = 0;
};

struct Response {
  std::uint64_t data_out = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t data_out_reg = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "addr=" << rq.addr
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "data_out=" << rsp.data_out
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct CoeffRamContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t addr = rq.addr;
    const std::uint64_t data_out_reg = st.data_out_reg;
    std::uint64_t data_out_reg_next = data_out_reg;
    std::uint64_t data_out = 0;
    // The RTL has no write port: mem is only ever set by the initial block to
    // DATA_WIDTH'(i + 1), so the memory is a constant table and the read is
    // simply a registered addr + 1.
    data_out_reg_next = (addr & mask_of(P::kAddrWidth)) + 1;
    data_out = data_out_reg_next;
    st.data_out_reg = data_out_reg_next;
    Response rsp;
    rsp.data_out = data_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class CoeffRamArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(CoeffRamArch);
  explicit CoeffRamArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = CoeffRamContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace coeff_ram
}  // namespace cbb_sc
