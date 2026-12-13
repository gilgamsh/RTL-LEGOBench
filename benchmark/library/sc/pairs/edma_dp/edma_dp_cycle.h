// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `edma_dp`.
//
// RTL: benchmark/library/rtl/edma_dp.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "edma_dp_params.h"

namespace cbb_sc {
namespace edma_dp {

template <typename P = Params>
class EdmaDpCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> nreset{"nreset"};
  sc_core::sc_in<std::uint64_t> master_active{"master_active"};
  sc_core::sc_in<std::uint64_t> update2d{"update2d"};
  sc_core::sc_in<std::uint64_t> datamode{"datamode"};
  sc_core::sc_in<std::uint64_t> ctrlmode{"ctrlmode"};
  sc_core::sc_in<std::uint64_t> stride_reg{"stride_reg"};
  sc_core::sc_in<std::uint64_t> count_reg{"count_reg"};
  sc_core::sc_in<std::uint64_t> inner_count_reload{"inner_count_reload"};
  sc_core::sc_in<std::uint64_t> srcaddr_reg{"srcaddr_reg"};
  sc_core::sc_in<std::uint64_t> dstaddr_reg{"dstaddr_reg"};
  sc_core::sc_in<std::uint64_t> access_in{"access_in"};
  sc_core::sc_in<std::uint64_t> packet_in_lo{"packet_in_lo"};
  sc_core::sc_in<std::uint64_t> packet_in_hi{"packet_in_hi"};
  sc_core::sc_in<std::uint64_t> wait_in{"wait_in"};
  sc_core::sc_out<std::uint64_t> count{"count"};
  sc_core::sc_out<std::uint64_t> srcaddr{"srcaddr"};
  sc_core::sc_out<std::uint64_t> dstaddr{"dstaddr"};
  sc_core::sc_out<std::uint64_t> wait_out{"wait_out"};
  sc_core::sc_out<std::uint64_t> access_out{"access_out"};
  sc_core::sc_out<std::uint64_t> packet_out_lo{"packet_out_lo"};
  sc_core::sc_out<std::uint64_t> packet_out_hi{"packet_out_hi"};

  SC_HAS_PROCESS(EdmaDpCycle);
  explicit EdmaDpCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << nreset.neg();
  }

 private:
  void eval() {
    const std::uint64_t nreset = this->nreset.read() ? 1u : 0u;
    const std::uint64_t master_active = this->master_active.read();
    const std::uint64_t update2d = this->update2d.read();
    const std::uint64_t datamode = this->datamode.read();
    const std::uint64_t ctrlmode = this->ctrlmode.read();
    const std::uint64_t stride_reg = this->stride_reg.read();
    const std::uint64_t count_reg = this->count_reg.read();
    const std::uint64_t inner_count_reload = this->inner_count_reload.read();
    const std::uint64_t srcaddr_reg = this->srcaddr_reg.read();
    const std::uint64_t dstaddr_reg = this->dstaddr_reg.read();
    const std::uint64_t access_in = this->access_in.read();
    const std::uint64_t packet_in_lo = this->packet_in_lo.read();
    const std::uint64_t packet_in_hi = this->packet_in_hi.read();
    const std::uint64_t wait_in = this->wait_in.read();
    const std::uint64_t packet_out_lo = packet_out_lo_;
    const std::uint64_t packet_out_hi = packet_out_hi_;
    const std::uint64_t access_out = access_out_;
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
    packet_out_lo_ = packet_out_lo_next;
    packet_out_hi_ = packet_out_hi_next;
    access_out_ = access_out_next;
    this->count.write(count);
    this->srcaddr.write(srcaddr);
    this->dstaddr.write(dstaddr);
    this->wait_out.write(wait_out);
    this->access_out.write(access_out_next);
    this->packet_out_lo.write(packet_out_lo_next);
    this->packet_out_hi.write(packet_out_hi_next);
  }

  std::uint64_t packet_out_lo_ = 0;
  std::uint64_t packet_out_hi_ = 0;
  std::uint64_t access_out_ = 0;
};

}  // namespace edma_dp
}  // namespace cbb_sc
