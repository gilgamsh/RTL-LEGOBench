// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `edma_regs`.
//
// RTL: benchmark/library/rtl/edma_regs.sv
// Contract: contracts/edma_0008.json
//
// EDMA register file.  The 104-bit EMESH packet is carried as two
// (lo, hi) ports because the SystemC companion's ports are 64-bit; the
// bit layout is otherwise unchanged.  AW=32 selects the RTL's
// `address_regs_32` generate branch.  `ctrlmode` and `irq` are hardwired
// by the RTL and the RTL comment on `manualmode` contradicts its own
// assignment (bit 3 is exposed un-inverted).
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "edma_regs_params.h"

namespace cbb_sc {
namespace edma_regs {

struct Request {
  std::uint64_t nreset = 0;
  std::uint64_t reg_access_in = 0;
  std::uint64_t reg_packet_in_lo = 0;
  std::uint64_t reg_packet_in_hi = 0;
  std::uint64_t fetch_access = 0;
  std::uint64_t fetch_packet_lo = 0;
  std::uint64_t fetch_packet_hi = 0;
  std::uint64_t count = 0;
  std::uint64_t dstaddr = 0;
  std::uint64_t srcaddr = 0;
  std::uint64_t dma_state = 0;
  std::uint64_t update = 0;
  std::uint64_t update2d = 0;
};

struct Response {
  std::uint64_t reg_wait_out = 0;
  std::uint64_t reg_access_out = 0;
  std::uint64_t reg_packet_out_lo = 0;
  std::uint64_t reg_packet_out_hi = 0;
  std::uint64_t dma_en = 0;
  std::uint64_t mastermode = 0;
  std::uint64_t manualmode = 0;
  std::uint64_t datamode = 0;
  std::uint64_t ctrlmode = 0;
  std::uint64_t chainmode = 0;
  std::uint64_t irq = 0;
  std::uint64_t next_descr = 0;
  std::uint64_t curr_descr = 0;
  std::uint64_t stride_reg = 0;
  std::uint64_t count_reg = 0;
  std::uint64_t inner_count_reload = 0;
  std::uint64_t dstaddr_reg = 0;
  std::uint64_t srcaddr_reg = 0;
  std::uint64_t secure_base_reg = 0;
  std::uint64_t secure_mask_reg = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t secure_base_reg = 0;
  std::uint64_t secure_mask_reg = 0;
  std::uint64_t config_reg = 0;
  std::uint64_t stride_reg = 0;
  std::uint64_t count_reg = 0;
  std::uint64_t inner_count_reload = 0;
  std::uint64_t srcaddr_reg = 0;
  std::uint64_t dstaddr_reg = 0;
  std::uint64_t status_reg = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "nreset=" << rq.nreset
     << "," "reg_access_in=" << rq.reg_access_in
     << "," "reg_packet_in_lo=" << rq.reg_packet_in_lo
     << "," "reg_packet_in_hi=" << rq.reg_packet_in_hi
     << "," "fetch_access=" << rq.fetch_access
     << "," "fetch_packet_lo=" << rq.fetch_packet_lo
     << "," "fetch_packet_hi=" << rq.fetch_packet_hi
     << "," "count=" << rq.count
     << "," "dstaddr=" << rq.dstaddr
     << "," "srcaddr=" << rq.srcaddr
     << "," "dma_state=" << rq.dma_state
     << "," "update=" << rq.update
     << "," "update2d=" << rq.update2d
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "reg_wait_out=" << rsp.reg_wait_out
     << "," "reg_access_out=" << rsp.reg_access_out
     << "," "reg_packet_out_lo=" << rsp.reg_packet_out_lo
     << "," "reg_packet_out_hi=" << rsp.reg_packet_out_hi
     << "," "dma_en=" << rsp.dma_en
     << "," "mastermode=" << rsp.mastermode
     << "," "manualmode=" << rsp.manualmode
     << "," "datamode=" << rsp.datamode
     << "," "ctrlmode=" << rsp.ctrlmode
     << "," "chainmode=" << rsp.chainmode
     << "," "irq=" << rsp.irq
     << "," "next_descr=" << rsp.next_descr
     << "," "curr_descr=" << rsp.curr_descr
     << "," "stride_reg=" << rsp.stride_reg
     << "," "count_reg=" << rsp.count_reg
     << "," "inner_count_reload=" << rsp.inner_count_reload
     << "," "dstaddr_reg=" << rsp.dstaddr_reg
     << "," "srcaddr_reg=" << rsp.srcaddr_reg
     << "," "secure_base_reg=" << rsp.secure_base_reg
     << "," "secure_mask_reg=" << rsp.secure_mask_reg
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct EdmaRegsContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t nreset = rq.nreset;
    const std::uint64_t reg_access_in = rq.reg_access_in;
    const std::uint64_t reg_packet_in_lo = rq.reg_packet_in_lo;
    const std::uint64_t reg_packet_in_hi = rq.reg_packet_in_hi;
    const std::uint64_t fetch_access = rq.fetch_access;
    const std::uint64_t fetch_packet_lo = rq.fetch_packet_lo;
    const std::uint64_t fetch_packet_hi = rq.fetch_packet_hi;
    const std::uint64_t count = rq.count;
    const std::uint64_t dstaddr = rq.dstaddr;
    const std::uint64_t srcaddr = rq.srcaddr;
    const std::uint64_t dma_state = rq.dma_state;
    const std::uint64_t update = rq.update;
    const std::uint64_t update2d = rq.update2d;
    const std::uint64_t secure_base_reg = st.secure_base_reg;
    const std::uint64_t secure_mask_reg = st.secure_mask_reg;
    const std::uint64_t config_reg = st.config_reg;
    const std::uint64_t stride_reg = st.stride_reg;
    const std::uint64_t count_reg = st.count_reg;
    const std::uint64_t inner_count_reload = st.inner_count_reload;
    const std::uint64_t srcaddr_reg = st.srcaddr_reg;
    const std::uint64_t dstaddr_reg = st.dstaddr_reg;
    const std::uint64_t status_reg = st.status_reg;
    std::uint64_t secure_base_reg_next = secure_base_reg;
    std::uint64_t secure_mask_reg_next = secure_mask_reg;
    std::uint64_t config_reg_next = config_reg;
    std::uint64_t stride_reg_next = stride_reg;
    std::uint64_t count_reg_next = count_reg;
    std::uint64_t inner_count_reload_next = inner_count_reload;
    std::uint64_t srcaddr_reg_next = srcaddr_reg;
    std::uint64_t dstaddr_reg_next = dstaddr_reg;
    std::uint64_t status_reg_next = status_reg;
    std::uint64_t reg_wait_out = 0;
    std::uint64_t reg_access_out = 0;
    std::uint64_t reg_packet_out_lo = 0;
    std::uint64_t reg_packet_out_hi = 0;
    std::uint64_t dma_en = 0;
    std::uint64_t mastermode = 0;
    std::uint64_t manualmode = 0;
    std::uint64_t datamode = 0;
    std::uint64_t ctrlmode = 0;
    std::uint64_t chainmode = 0;
    std::uint64_t irq = 0;
    std::uint64_t next_descr = 0;
    std::uint64_t curr_descr = 0;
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

    const std::uint64_t pk_lo = reg_packet_in_lo;
    const std::uint64_t pk_hi = reg_packet_in_hi & mask_of(P::kPwHigh);

    // ---- packet2emesh decode
    const std::uint64_t write_in = bit_of(pk_lo, pk_hi, 0);
    const std::uint64_t dstaddr_in = extract(pk_lo, pk_hi, 8, P::kAw);
    const std::uint64_t data_in = extract(pk_lo, pk_hi, 8 + P::kAw, P::kAw);

    const std::uint64_t reg_write = write_in & reg_access_in;
    auto is_addr = [&](std::uint64_t addr) -> std::uint64_t {
      return (dstaddr_in == addr) ? 1u : 0u;
    };
    const std::uint64_t config_write  = reg_write & is_addr(0);
    const std::uint64_t stride_write  = reg_write & is_addr(1);
    const std::uint64_t count_write   = reg_write & is_addr(2);
    const std::uint64_t src0_write    = reg_write & is_addr(3);
    const std::uint64_t dst0_write    = reg_write & is_addr(4);
    const std::uint64_t status_write  = reg_write & is_addr(7);
    const std::uint64_t secbase_write = reg_write & is_addr(8);
    const std::uint64_t secmask_write = reg_write & is_addr(9);

    // ---- sequential
    if (nreset == 0) {
      secure_base_reg_next = 0; secure_mask_reg_next = 0;
      config_reg_next = 0; stride_reg_next = 0;
      count_reg_next = 0; inner_count_reload_next = 0;
      srcaddr_reg_next = 0; dstaddr_reg_next = 0; status_reg_next = 0;
    } else {
      secure_base_reg_next = (secbase_write != 0) ? (data_in & mask_of(P::kAw)) : secure_base_reg;
      secure_mask_reg_next = (secmask_write != 0) ? (data_in & mask_of(P::kAw)) : secure_mask_reg;
      config_reg_next = (config_write != 0) ? data_in : config_reg;
      stride_reg_next = (stride_write != 0) ? data_in : stride_reg;
      if (count_write != 0) {
        count_reg_next = data_in;
        inner_count_reload_next = data_in & 0xFFFFu;
      } else if (update != 0) {
        count_reg_next = count & mask_of(32);
        inner_count_reload_next = inner_count_reload;
      } else {
        count_reg_next = count_reg;
        inner_count_reload_next = inner_count_reload;
      }
      // AW <= 32 build: a single 32-bit address register per direction.
      const std::uint64_t addr_update = ((update != 0) && (update2d == 0)) ? 1u : 0u;
      srcaddr_reg_next = (src0_write != 0)
                             ? (data_in & mask_of(P::kAw))
                             : ((addr_update != 0) ? (srcaddr & mask_of(P::kAw)) : srcaddr_reg);
      dstaddr_reg_next = (dst0_write != 0)
                             ? (data_in & mask_of(P::kAw))
                             : ((addr_update != 0) ? (dstaddr & mask_of(P::kAw)) : dstaddr_reg);
      if (status_write != 0) {
        status_reg_next = data_in;
      } else if (config_write != 0) {
        // {next_descr, 12'd0, dma_state} from the PRE-edge config register.
        status_reg_next = (((config_reg >> 16) & 0xFFFFu) << 16) | (dma_state & 0xFu);
      } else {
        status_reg_next = status_reg;
      }
    }

    // ---- continuous assigns of the POST-edge registers
    dma_en     = config_reg_next & 1u;
    mastermode = (config_reg_next >> 1) & 1u;
    chainmode  = (config_reg_next >> 2) & 1u;
    manualmode = (config_reg_next >> 3) & 1u;
    datamode   = (config_reg_next >> 5) & 3u;
    ctrlmode   = 0;  // RTL: assign ctrlmode = 5'd0
    next_descr = (config_reg_next >> 16) & 0xFFFFu;
    curr_descr = (status_reg_next >> 16) & 0xFFFFu;
    reg_wait_out   = 0;              // RTL: not used
    reg_access_out = fetch_access;   // fetch passthrough
    reg_packet_out_lo = fetch_packet_lo;
    reg_packet_out_hi = fetch_packet_hi & mask_of(P::kPwHigh);
    irq = 0;                         // RTL: hardwired to 0
    st.secure_base_reg = secure_base_reg_next;
    st.secure_mask_reg = secure_mask_reg_next;
    st.config_reg = config_reg_next;
    st.stride_reg = stride_reg_next;
    st.count_reg = count_reg_next;
    st.inner_count_reload = inner_count_reload_next;
    st.srcaddr_reg = srcaddr_reg_next;
    st.dstaddr_reg = dstaddr_reg_next;
    st.status_reg = status_reg_next;
    Response rsp;
    rsp.reg_wait_out = reg_wait_out;
    rsp.reg_access_out = reg_access_out;
    rsp.reg_packet_out_lo = reg_packet_out_lo;
    rsp.reg_packet_out_hi = reg_packet_out_hi;
    rsp.dma_en = dma_en;
    rsp.mastermode = mastermode;
    rsp.manualmode = manualmode;
    rsp.datamode = datamode;
    rsp.ctrlmode = ctrlmode;
    rsp.chainmode = chainmode;
    rsp.irq = irq;
    rsp.next_descr = next_descr;
    rsp.curr_descr = curr_descr;
    rsp.stride_reg = stride_reg_next;
    rsp.count_reg = count_reg_next;
    rsp.inner_count_reload = inner_count_reload_next;
    rsp.dstaddr_reg = dstaddr_reg_next;
    rsp.srcaddr_reg = srcaddr_reg_next;
    rsp.secure_base_reg = secure_base_reg_next;
    rsp.secure_mask_reg = secure_mask_reg_next;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class EdmaRegsArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(EdmaRegsArch);
  explicit EdmaRegsArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = EdmaRegsContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace edma_regs
}  // namespace cbb_sc
