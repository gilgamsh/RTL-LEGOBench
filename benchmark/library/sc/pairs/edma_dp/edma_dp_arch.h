// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `edma_dp`.
//
// RTL: benchmark/library/rtl/edma_dp.sv
// Contract: contracts/edma_0008.json
//
// EDMA datapath.  The 104-bit EMESH packet is carried as two (lo, hi)
// ports because the SystemC companion's ports are 64-bit.  Asynchronous
// active-low reset.  The output packet/access register is only updated
// while wait_in is low.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "edma_dp_params.h"

namespace cbb_sc {
namespace edma_dp {

struct Request {
  std::uint64_t nreset = 0;
  std::uint64_t master_active = 0;
  std::uint64_t update2d = 0;
  std::uint64_t datamode = 0;
  std::uint64_t ctrlmode = 0;
  std::uint64_t stride_reg = 0;
  std::uint64_t count_reg = 0;
  std::uint64_t inner_count_reload = 0;
  std::uint64_t srcaddr_reg = 0;
  std::uint64_t dstaddr_reg = 0;
  std::uint64_t access_in = 0;
  std::uint64_t packet_in_lo = 0;
  std::uint64_t packet_in_hi = 0;
  std::uint64_t wait_in = 0;
};

struct Response {
  std::uint64_t count = 0;
  std::uint64_t srcaddr = 0;
  std::uint64_t dstaddr = 0;
  std::uint64_t wait_out = 0;
  std::uint64_t access_out = 0;
  std::uint64_t packet_out_lo = 0;
  std::uint64_t packet_out_hi = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t packet_out_lo = 0;
  std::uint64_t packet_out_hi = 0;
  std::uint64_t access_out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "nreset=" << rq.nreset
     << "," "master_active=" << rq.master_active
     << "," "update2d=" << rq.update2d
     << "," "datamode=" << rq.datamode
     << "," "ctrlmode=" << rq.ctrlmode
     << "," "stride_reg=" << rq.stride_reg
     << "," "count_reg=" << rq.count_reg
     << "," "inner_count_reload=" << rq.inner_count_reload
     << "," "srcaddr_reg=" << rq.srcaddr_reg
     << "," "dstaddr_reg=" << rq.dstaddr_reg
     << "," "access_in=" << rq.access_in
     << "," "packet_in_lo=" << rq.packet_in_lo
     << "," "packet_in_hi=" << rq.packet_in_hi
     << "," "wait_in=" << rq.wait_in
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "count=" << rsp.count
     << "," "srcaddr=" << rsp.srcaddr
     << "," "dstaddr=" << rsp.dstaddr
     << "," "wait_out=" << rsp.wait_out
     << "," "access_out=" << rsp.access_out
     << "," "packet_out_lo=" << rsp.packet_out_lo
     << "," "packet_out_hi=" << rsp.packet_out_hi
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct EdmaDpContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t nreset = rq.nreset;
    const std::uint64_t master_active = rq.master_active;
    const std::uint64_t update2d = rq.update2d;
    const std::uint64_t datamode = rq.datamode;
    const std::uint64_t ctrlmode = rq.ctrlmode;
    const std::uint64_t stride_reg = rq.stride_reg;
    const std::uint64_t count_reg = rq.count_reg;
    const std::uint64_t inner_count_reload = rq.inner_count_reload;
    const std::uint64_t srcaddr_reg = rq.srcaddr_reg;
    const std::uint64_t dstaddr_reg = rq.dstaddr_reg;
    const std::uint64_t access_in = rq.access_in;
    const std::uint64_t packet_in_lo = rq.packet_in_lo;
    const std::uint64_t packet_in_hi = rq.packet_in_hi;
    const std::uint64_t wait_in = rq.wait_in;
    const std::uint64_t packet_out_lo = st.packet_out_lo;
    const std::uint64_t packet_out_hi = st.packet_out_hi;
    const std::uint64_t access_out = st.access_out;
    std::uint64_t packet_out_lo_next = packet_out_lo;
    std::uint64_t packet_out_hi_next = packet_out_hi;
    std::uint64_t access_out_next = access_out;
    std::uint64_t count = 0;
    std::uint64_t srcaddr = 0;
    std::uint64_t dstaddr = 0;
    std::uint64_t wait_out = 0;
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

    // ---- COUNT UPDATE (combinational)
    if (nreset == 0) {
      count = 0;
    } else if (update2d != 0) {
      count = (((((count_reg >> 16) & 0xFFFFu) - 1u) & 0xFFFFu) << 16) |
              (inner_count_reload & 0xFFFFu);
    } else {
      count = (((count_reg >> 16) & 0xFFFFu) << 16) |
              ((((count_reg & 0xFFFFu) - 1u) & 0xFFFFu));
    }

    // ---- ADDRESS INCREMENT: the stride halves are sign-extended to AW bits.
    const std::int64_t stride_lo = sign_extend(stride_reg & 0xFFFFu, 16);
    const std::int64_t stride_hi = sign_extend((stride_reg >> 16) & 0xFFFFu, 16);
    srcaddr = (srcaddr_reg + static_cast<std::uint64_t>(stride_lo)) & mask_of(P::kAw);
    dstaddr = (dstaddr_reg + static_cast<std::uint64_t>(stride_hi)) & mask_of(P::kAw);

    // ---- packet2emesh on the incoming packet
    const std::uint64_t pi_lo = packet_in_lo;
    const std::uint64_t pi_hi = packet_in_hi & mask_of(P::kPwHigh);
    const std::uint64_t write_in = bit_of(pi_lo, pi_hi, 0);
    const std::uint64_t datamode_in = extract(pi_lo, pi_hi, 1, 2);
    const std::uint64_t ctrlmode_in = extract(pi_lo, pi_hi, 3, 5);
    const std::uint64_t dstaddr_in = extract(pi_lo, pi_hi, 8, P::kAw);
    const std::uint64_t data_in = extract(pi_lo, pi_hi, 8 + P::kAw, P::kAw);
    const std::uint64_t srcaddr_in = extract(pi_lo, pi_hi, 8 + 2 * P::kAw, P::kAw);

    // ---- master/slave field selection
    const std::uint64_t write_out = (master_active != 0) ? 0u : write_in;
    const std::uint64_t datamode_out = (master_active != 0) ? (datamode & 3u) : datamode_in;
    const std::uint64_t ctrlmode_out = (master_active != 0) ? (ctrlmode & 31u) : ctrlmode_in;
    const std::uint64_t dstaddr_out = (master_active != 0) ? (dstaddr & mask_of(P::kAw)) : dstaddr_in;
    const std::uint64_t data_out = (master_active != 0) ? 0u : data_in;
    const std::uint64_t srcaddr_out = (master_active != 0) ? 0u : srcaddr_in;

    // ---- emesh2packet
    std::uint64_t pk_lo = 0;
    std::uint64_t pk_hi = 0;
    set_bits(pk_lo, pk_hi, 0, 1, write_out);
    set_bits(pk_lo, pk_hi, 1, 2, datamode_out);
    set_bits(pk_lo, pk_hi, 3, 5, ctrlmode_out);
    set_bits(pk_lo, pk_hi, 8, P::kAw, dstaddr_out);
    set_bits(pk_lo, pk_hi, 8 + P::kAw, P::kAw, data_out);
    set_bits(pk_lo, pk_hi, 8 + 2 * P::kAw, P::kAw, srcaddr_out);

    // ---- output capture, gated by wait_in
    if (nreset == 0) {
      packet_out_lo_next = 0;
      packet_out_hi_next = 0;
      access_out_next = 0;
    } else if (wait_in == 0) {
      packet_out_lo_next = pk_lo;
      packet_out_hi_next = pk_hi & mask_of(P::kPwHigh);
      access_out_next = ((access_in != 0) || (master_active != 0)) ? 1u : 0u;
    }

    wait_out = wait_in;  // RTL: wait passes straight through
    st.packet_out_lo = packet_out_lo_next;
    st.packet_out_hi = packet_out_hi_next;
    st.access_out = access_out_next;
    Response rsp;
    rsp.count = count;
    rsp.srcaddr = srcaddr;
    rsp.dstaddr = dstaddr;
    rsp.wait_out = wait_out;
    rsp.access_out = access_out_next;
    rsp.packet_out_lo = packet_out_lo_next;
    rsp.packet_out_hi = packet_out_hi_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EdmaDpArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(EdmaDpArch);
  explicit EdmaDpArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = EdmaDpContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace edma_dp
}  // namespace cbb_sc
