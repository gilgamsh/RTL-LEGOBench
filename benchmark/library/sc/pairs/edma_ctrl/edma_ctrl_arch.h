// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `edma_ctrl`.
//
// RTL: benchmark/library/rtl/edma_ctrl.sv
// Contract: contracts/edma_0008.json
//
// EDMA control FSM.  Asynchronous active-low reset.  Five descriptor
// words are fetched from descr_base + {0,8,16,24,32} while FETCH0..FETCH4
// are held off by reg_wait_in.  `dma_error` is the security violation.
// The 104-bit fetch packet is carried as two (lo, hi) ports.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "edma_ctrl_params.h"

namespace cbb_sc {
namespace edma_ctrl {

struct Request {
  std::uint64_t nreset = 0;
  std::uint64_t dma_en = 0;
  std::uint64_t chainmode = 0;
  std::uint64_t manualmode = 0;
  std::uint64_t mastermode = 0;
  std::uint64_t count = 0;
  std::uint64_t curr_descr = 0;
  std::uint64_t next_descr = 0;
  std::uint64_t reg_wait_in = 0;
  std::uint64_t access_in = 0;
  std::uint64_t wait_in = 0;
  std::uint64_t sec_violation = 0;
};

struct Response {
  std::uint64_t fetch_access = 0;
  std::uint64_t fetch_packet_lo = 0;
  std::uint64_t fetch_packet_hi = 0;
  std::uint64_t dma_state = 0;
  std::uint64_t update = 0;
  std::uint64_t update2d = 0;
  std::uint64_t master_active = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t dma_state = 0;
  std::uint64_t descr_base = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "nreset=" << rq.nreset
     << "," "dma_en=" << rq.dma_en
     << "," "chainmode=" << rq.chainmode
     << "," "manualmode=" << rq.manualmode
     << "," "mastermode=" << rq.mastermode
     << "," "count=" << rq.count
     << "," "curr_descr=" << rq.curr_descr
     << "," "next_descr=" << rq.next_descr
     << "," "reg_wait_in=" << rq.reg_wait_in
     << "," "access_in=" << rq.access_in
     << "," "wait_in=" << rq.wait_in
     << "," "sec_violation=" << rq.sec_violation
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "fetch_access=" << rsp.fetch_access
     << "," "fetch_packet_lo=" << rsp.fetch_packet_lo
     << "," "fetch_packet_hi=" << rsp.fetch_packet_hi
     << "," "dma_state=" << rsp.dma_state
     << "," "update=" << rsp.update
     << "," "update2d=" << rsp.update2d
     << "," "master_active=" << rsp.master_active
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct EdmaCtrlContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t nreset = rq.nreset;
    const std::uint64_t dma_en = rq.dma_en;
    const std::uint64_t chainmode = rq.chainmode;
    const std::uint64_t manualmode = rq.manualmode;
    const std::uint64_t mastermode = rq.mastermode;
    const std::uint64_t count = rq.count;
    const std::uint64_t curr_descr = rq.curr_descr;
    const std::uint64_t next_descr = rq.next_descr;
    const std::uint64_t reg_wait_in = rq.reg_wait_in;
    const std::uint64_t access_in = rq.access_in;
    const std::uint64_t wait_in = rq.wait_in;
    const std::uint64_t sec_violation = rq.sec_violation;
    const std::uint64_t dma_state = st.dma_state;
    const std::uint64_t descr_base = st.descr_base;
    std::uint64_t dma_state_next = dma_state;
    std::uint64_t descr_base_next = descr_base;
    std::uint64_t fetch_access = 0;
    std::uint64_t fetch_packet_lo = 0;
    std::uint64_t fetch_packet_hi = 0;
    std::uint64_t update = 0;
    std::uint64_t update2d = 0;
    std::uint64_t master_active = 0;
    // EMESH packet bit accessors: the 104-bit packet is carried as two words
    // because the SystemC companion's ports are 64-bit.
    auto bit_of = [](std::uint64_t lo, std::uint64_t hi, int i) -> std::uint64_t {
      return (i < 64) ? ((lo >> i) & 1u) : ((hi >> (i - 64)) & 1u);
    };
    auto extract = [](std::uint64_t lo, std::uint64_t hi, int base, int w) -> std::uint64_t {
      std::uint64_t v = 0;
      for (int i = 0; i < w; ++i) {
        const int b = base + i;
        const std::uint64_t bit = (b < 64) ? ((lo >> b) & 1u) : ((hi >> (b - 64)) & 1u);
        v |= bit << i;
      }
      return v;
    };
    auto set_bits = [](std::uint64_t& lo, std::uint64_t& hi, int base, int w, std::uint64_t v) {
      for (int i = 0; i < w; ++i) {
        const int b = base + i;
        if (((v >> i) & 1u) != 0) {
          if (b < 64) lo |= (std::uint64_t{1} << b); else hi |= (std::uint64_t{1} << (b - 64));
        }
      }
    };

    const std::uint64_t st_v = dma_state & 0xFu;
    const std::uint64_t dma_error = sec_violation & 1u;
    const std::uint64_t incount_zero = ((count & 0xFFFFu) == 0) ? 1u : 0u;
    const std::uint64_t outcount_zero = (((count >> 16) & 0xFFFFu) <= 1u) ? 1u : 0u;

    // ---- combinational signals that the FSM itself consumes
    const std::uint64_t master_active_v =
        ((mastermode != 0) && (st_v == 6) && (incount_zero == 0)) ? 1u : 0u;
    const std::uint64_t update_v =
        ((wait_in == 0) && ((master_active_v != 0) || (access_in != 0) || (st_v == 7))) ? 1u : 0u;
    const std::uint64_t update2d_v = ((wait_in == 0) && (st_v == 7)) ? 1u : 0u;

    // ---- FSM (DMA_IDLE=0, FETCH0..4=1..5, INNER=6, OUTER=7, DONE=8, ERROR=9)
    std::uint64_t st_next = st_v;
    if (dma_error != 0) {
      st_next = 9;
    } else {
      switch (st_v) {
        case 0: {
          const std::uint64_t sel = ((dma_en & 1u) << 1) | (manualmode & 1u);
          if ((sel & 0x2u) == 0) st_next = 0;       // 2'b0? stays idle
          else if (sel == 3) st_next = 6;           // 2'b11 manual immediate
          else st_next = 1;                         // 2'b10 descriptor fetch
          break;
        }
        case 1: st_next = (reg_wait_in != 0) ? 1 : 2; break;
        case 2: st_next = (reg_wait_in != 0) ? 2 : 3; break;
        case 3: st_next = (reg_wait_in != 0) ? 3 : 4; break;
        case 4: st_next = (reg_wait_in != 0) ? 4 : 5; break;
        case 5: st_next = (reg_wait_in != 0) ? 5 : 6; break;
        case 6: st_next = (incount_zero != 0) ? ((outcount_zero != 0) ? 8 : 7) : 6; break;
        case 7: st_next = (update_v != 0) ? 6 : 7; break;
        case 8: {
          const std::uint64_t sel = ((chainmode & 1u) << 1) | (manualmode & 1u);
          if ((sel & 0x2u) == 0) st_next = 8;       // 2'b0? stays done
          else if (sel == 3) st_next = 0;           // 2'b11 back to idle
          else st_next = 1;                         // 2'b10 next descriptor
          break;
        }
        case 9: st_next = (dma_en != 0) ? 9 : 0; break;
        default: break;
      }
    }

    // ---- descriptor base latch
    descr_base_next = descr_base;
    if (nreset == 0) {
      descr_base_next = 0;
    } else if (((st_v == 0) && (dma_en != 0) && (manualmode == 0)) ||
               ((st_v == 8) && (chainmode != 0) && (manualmode == 0))) {
      descr_base_next = next_descr & 0xFFFFu;
    }
    dma_state_next = st_next;

    // ---- fetch address/register decode and EMESH fetch packet, built from the
    // POST-edge state so it matches the RTL's continuous assigns.
    std::uint64_t fetch_addr = descr_base_next;
    std::uint64_t reg_addr = 0;
    switch (st_next) {
      case 2: fetch_addr = (descr_base_next + 8u) & 0xFFFFu;  reg_addr = 2; break;
      case 3: fetch_addr = (descr_base_next + 16u) & 0xFFFFu; reg_addr = 3; break;
      case 4: fetch_addr = (descr_base_next + 24u) & 0xFFFFu; reg_addr = 4; break;
      case 5: fetch_addr = (descr_base_next + 32u) & 0xFFFFu; reg_addr = 1; break;  // EDMA_STRIDE
      default: break;
    }
    // srcaddr_out = {{AW-11{1'b0}}, ID, reg_addr, 2'b0} with ID = 4'b0000.
    const std::uint64_t srcaddr_out = (reg_addr << 2) & mask_of(P::kAw);

    std::uint64_t pk_lo = 0;
    std::uint64_t pk_hi = 0;
    set_bits(pk_lo, pk_hi, 0, 1, 0);                  // read packet
    set_bits(pk_lo, pk_hi, 1, 2, 3);                  // word mode
    set_bits(pk_lo, pk_hi, 3, 5, 0);
    set_bits(pk_lo, pk_hi, 8, P::kAw, fetch_addr);
    set_bits(pk_lo, pk_hi, 8 + P::kAw, P::kAw, 0);
    set_bits(pk_lo, pk_hi, 8 + 2 * P::kAw, P::kAw, srcaddr_out);
    fetch_packet_lo = pk_lo;
    fetch_packet_hi = pk_hi & mask_of(P::kPwHigh);

    // ---- remaining continuous assigns of the POST-edge state
    fetch_access = ((st_next >= 1) && (st_next <= 5)) ? 1u : 0u;
    master_active = ((mastermode != 0) && (st_next == 6) && (incount_zero == 0)) ? 1u : 0u;
    update = ((wait_in == 0) && ((master_active != 0) || (access_in != 0) || (st_next == 7)))
                 ? 1u : 0u;
    update2d = ((wait_in == 0) && (st_next == 7)) ? 1u : 0u;
    st.dma_state = dma_state_next;
    st.descr_base = descr_base_next;
    Response rsp;
    rsp.fetch_access = fetch_access;
    rsp.fetch_packet_lo = fetch_packet_lo;
    rsp.fetch_packet_hi = fetch_packet_hi;
    rsp.dma_state = dma_state_next;
    rsp.update = update;
    rsp.update2d = update2d;
    rsp.master_active = master_active;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EdmaCtrlArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(EdmaCtrlArch);
  explicit EdmaCtrlArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = EdmaCtrlContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace edma_ctrl
}  // namespace cbb_sc
