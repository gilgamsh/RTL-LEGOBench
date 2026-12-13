// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `edma_regs`.
//
// RTL: benchmark/library/rtl/edma_regs.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "edma_regs_params.h"

namespace cbb_sc {
namespace edma_regs {

template <typename P = Params>
class EdmaRegsCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> nreset{"nreset"};
  sc_core::sc_in<std::uint64_t> reg_access_in{"reg_access_in"};
  sc_core::sc_in<std::uint64_t> reg_packet_in_lo{"reg_packet_in_lo"};
  sc_core::sc_in<std::uint64_t> reg_packet_in_hi{"reg_packet_in_hi"};
  sc_core::sc_in<std::uint64_t> fetch_access{"fetch_access"};
  sc_core::sc_in<std::uint64_t> fetch_packet_lo{"fetch_packet_lo"};
  sc_core::sc_in<std::uint64_t> fetch_packet_hi{"fetch_packet_hi"};
  sc_core::sc_in<std::uint64_t> count{"count"};
  sc_core::sc_in<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_in<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_in<std::uint64_t> dma_state{"dma_state"};
  sc_core::sc_in<std::uint64_t> update{"update"};
  sc_core::sc_in<std::uint64_t> update2d{"update2d"};
  sc_core::sc_out<std::uint64_t> reg_wait_out{"reg_wait_out"};
  sc_core::sc_out<std::uint64_t> reg_access_out{"reg_access_out"};
  sc_core::sc_out<std::uint64_t> reg_packet_out_lo{"reg_packet_out_lo"};
  sc_core::sc_out<std::uint64_t> reg_packet_out_hi{"reg_packet_out_hi"};
  sc_core::sc_out<std::uint64_t> dma_en{"dma_en"};
  sc_core::sc_out<std::uint64_t> mastermode{"mastermode"};
  sc_core::sc_out<std::uint64_t> manualmode{"manualmode"};
  sc_core::sc_out<std::uint64_t> datamode{"datamode"};
  sc_core::sc_out<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_out<std::uint64_t> chainmode{"chainmode"};
  sc_core::sc_out<std::uint64_t> irq{"irq"};
  sc_core::sc_out<std::uint64_t> next_descr{"next_descr"};
  sc_core::sc_out<std::uint64_t> curr_descr{"curr_descr"};
  sc_core::sc_out<std::uint64_t> stride_reg{"stride_reg"};
  sc_core::sc_out<std::uint64_t> count_reg{"count_reg"};
  sc_core::sc_out<std::uint64_t> inner_count_reload{"inner_count_reload"};
  sc_core::sc_out<std::uint64_t> dstaddr_reg{"dstaddr_reg"};
  sc_core::sc_out<std::uint64_t> srcaddr_reg{"srcaddr_reg"};
  sc_core::sc_out<std::uint64_t> secure_base_reg{"secure_base_reg"};
  sc_core::sc_out<std::uint64_t> secure_mask_reg{"secure_mask_reg"};

  SC_HAS_PROCESS(EdmaRegsCycle);
  explicit EdmaRegsCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << nreset.neg();
  }

 private:
  void eval() {
    const std::uint64_t nreset = this->nreset.read() ? 1u : 0u;
    const std::uint64_t reg_access_in = this->reg_access_in.read();
    const std::uint64_t reg_packet_in_lo = this->reg_packet_in_lo.read();
    const std::uint64_t reg_packet_in_hi = this->reg_packet_in_hi.read();
    const std::uint64_t fetch_access = this->fetch_access.read();
    const std::uint64_t fetch_packet_lo = this->fetch_packet_lo.read();
    const std::uint64_t fetch_packet_hi = this->fetch_packet_hi.read();
    const std::uint64_t count = this->count.read();
    const std::uint64_t dstaddr = this->dstaddr.read();
    const std::uint64_t srcaddr = this->srcaddr.read();
    const std::uint64_t dma_state = this->dma_state.read();
    const std::uint64_t update = this->update.read();
    const std::uint64_t update2d = this->update2d.read();
    const std::uint64_t secure_base_reg = secure_base_reg_;
    const std::uint64_t secure_mask_reg = secure_mask_reg_;
    const std::uint64_t config_reg = config_reg_;
    const std::uint64_t stride_reg = stride_reg_;
    const std::uint64_t count_reg = count_reg_;
    const std::uint64_t inner_count_reload = inner_count_reload_;
    const std::uint64_t srcaddr_reg = srcaddr_reg_;
    const std::uint64_t dstaddr_reg = dstaddr_reg_;
    const std::uint64_t status_reg = status_reg_;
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
    secure_base_reg_ = secure_base_reg_next;
    secure_mask_reg_ = secure_mask_reg_next;
    config_reg_ = config_reg_next;
    stride_reg_ = stride_reg_next;
    count_reg_ = count_reg_next;
    inner_count_reload_ = inner_count_reload_next;
    srcaddr_reg_ = srcaddr_reg_next;
    dstaddr_reg_ = dstaddr_reg_next;
    status_reg_ = status_reg_next;
    this->reg_wait_out.write(reg_wait_out);
    this->reg_access_out.write(reg_access_out);
    this->reg_packet_out_lo.write(reg_packet_out_lo);
    this->reg_packet_out_hi.write(reg_packet_out_hi);
    this->dma_en.write(dma_en);
    this->mastermode.write(mastermode);
    this->manualmode.write(manualmode);
    this->datamode.write(datamode);
    this->ctrlmode.write(ctrlmode);
    this->chainmode.write(chainmode);
    this->irq.write(irq);
    this->next_descr.write(next_descr);
    this->curr_descr.write(curr_descr);
    this->stride_reg.write(stride_reg_next);
    this->count_reg.write(count_reg_next);
    this->inner_count_reload.write(inner_count_reload_next);
    this->dstaddr_reg.write(dstaddr_reg_next);
    this->srcaddr_reg.write(srcaddr_reg_next);
    this->secure_base_reg.write(secure_base_reg_next);
    this->secure_mask_reg.write(secure_mask_reg_next);
  }

  std::uint64_t secure_base_reg_ = 0;
  std::uint64_t secure_mask_reg_ = 0;
  std::uint64_t config_reg_ = 0;
  std::uint64_t stride_reg_ = 0;
  std::uint64_t count_reg_ = 0;
  std::uint64_t inner_count_reload_ = 0;
  std::uint64_t srcaddr_reg_ = 0;
  std::uint64_t dstaddr_reg_ = 0;
  std::uint64_t status_reg_ = 0;
};

}  // namespace edma_regs
}  // namespace cbb_sc
