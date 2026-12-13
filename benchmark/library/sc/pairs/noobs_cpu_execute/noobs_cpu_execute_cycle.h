// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `noobs_cpu_execute`.
//
// RTL: benchmark/library/rtl/noobs_cpu_defines.vh
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_execute_params.h"

namespace cbb_sc {
namespace noobs_cpu_execute {

template <typename P = Params>
class ExecuteCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset_{"reset_"};
  sc_core::sc_in<std::uint64_t> cycle_counter{"cycle_counter"};
  sc_core::sc_in<std::uint64_t> print_en{"print_en"};
  sc_core::sc_in<std::uint64_t> latch_ret_addr{"latch_ret_addr"};
  sc_core::sc_in<std::uint64_t> sp_msb_10_8{"sp_msb_10_8"};
  sc_core::sc_in<std::uint64_t> reg0{"reg0"};
  sc_core::sc_in<std::uint64_t> reg1{"reg1"};
  sc_core::sc_in<std::uint64_t> reg2{"reg2"};
  sc_core::sc_in<std::uint64_t> reg3{"reg3"};
  sc_core::sc_in<std::uint64_t> cr{"cr"};
  sc_core::sc_in<std::uint64_t> next_addr{"next_addr"};
  sc_core::sc_in<std::uint64_t> execute_en{"execute_en"};
  sc_core::sc_in<std::uint64_t> reg_src0_data{"reg_src0_data"};
  sc_core::sc_in<std::uint64_t> reg_src1_data{"reg_src1_data"};
  sc_core::sc_in<std::uint64_t> imm_data{"imm_data"};
  sc_core::sc_in<std::uint64_t> imm_data_vld{"imm_data_vld"};
  sc_core::sc_in<std::uint64_t> dst_reg{"dst_reg"};
  sc_core::sc_in<std::uint64_t> dst_addr{"dst_addr"};
  sc_core::sc_in<std::uint64_t> exec_ctrl{"exec_ctrl"};
  sc_core::sc_in<std::uint64_t> d_mem_data_in{"d_mem_data_in"};
  sc_core::sc_out<std::uint64_t> cr_update{"cr_update"};
  sc_core::sc_out<std::uint64_t> cr_update_en{"cr_update_en"};
  sc_core::sc_out<std::uint64_t> reg_wr_data{"reg_wr_data"};
  sc_core::sc_out<std::uint64_t> reg_wr_sel{"reg_wr_sel"};
  sc_core::sc_out<std::uint64_t> reg_wr_en{"reg_wr_en"};
  sc_core::sc_out<std::uint64_t> d_mem_addr{"d_mem_addr"};
  sc_core::sc_out<std::uint64_t> d_mem_data_out{"d_mem_data_out"};
  sc_core::sc_out<std::uint64_t> d_mem_en{"d_mem_en"};
  sc_core::sc_out<std::uint64_t> d_mem_rd{"d_mem_rd"};
  sc_core::sc_out<std::uint64_t> d_mem_wr{"d_mem_wr"};
  sc_core::sc_out<std::uint64_t> pc_branch{"pc_branch"};
  sc_core::sc_out<std::uint64_t> ret_addr{"ret_addr"};
  sc_core::sc_out<std::uint64_t> ret_addr_en{"ret_addr_en"};
  sc_core::sc_out<std::uint64_t> status_reg{"status_reg"};

  SC_HAS_PROCESS(ExecuteCycle);
  explicit ExecuteCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset_.neg();
  }

 private:
  void eval() {
    const std::uint64_t reset_ = this->reset_.read() ? 1u : 0u;
    const std::uint64_t cycle_counter = this->cycle_counter.read();
    const std::uint64_t print_en = this->print_en.read();
    const std::uint64_t latch_ret_addr = this->latch_ret_addr.read();
    const std::uint64_t sp_msb_10_8 = this->sp_msb_10_8.read();
    const std::uint64_t reg0 = this->reg0.read();
    const std::uint64_t reg1 = this->reg1.read();
    const std::uint64_t reg2 = this->reg2.read();
    const std::uint64_t reg3 = this->reg3.read();
    const std::uint64_t cr = this->cr.read();
    const std::uint64_t next_addr = this->next_addr.read();
    const std::uint64_t execute_en = this->execute_en.read();
    const std::uint64_t reg_src0_data = this->reg_src0_data.read();
    const std::uint64_t reg_src1_data = this->reg_src1_data.read();
    const std::uint64_t imm_data = this->imm_data.read();
    const std::uint64_t imm_data_vld = this->imm_data_vld.read();
    const std::uint64_t dst_reg = this->dst_reg.read();
    const std::uint64_t dst_addr = this->dst_addr.read();
    const std::uint64_t exec_ctrl = this->exec_ctrl.read();
    const std::uint64_t d_mem_data_in = this->d_mem_data_in.read();
    const std::uint64_t sr = sr_;
    const std::uint64_t exec_ctrl_1D = exec_ctrl_1D_;
    const std::uint64_t execute_en_1D = execute_en_1D_;
    const std::uint64_t dst_reg_wr_sel = dst_reg_wr_sel_;
    const std::uint64_t ret_addr0 = ret_addr0_;
    const std::uint64_t ret_addr1 = ret_addr1_;
    const std::uint64_t store_ret_addr_upper = store_ret_addr_upper_;
    const std::uint64_t store_ret_addr_lower = store_ret_addr_lower_;
    const std::uint64_t ret_addr_en = ret_addr_en_;
    const std::uint64_t sp_lsb_7_0 = sp_lsb_7_0_;
    const std::uint64_t dst_addr_q = dst_addr_q_;
    std::uint64_t sr_next = sr;
    std::uint64_t exec_ctrl_1D_next = exec_ctrl_1D;
    std::uint64_t execute_en_1D_next = execute_en_1D;
    std::uint64_t dst_reg_wr_sel_next = dst_reg_wr_sel;
    std::uint64_t ret_addr0_next = ret_addr0;
    std::uint64_t ret_addr1_next = ret_addr1;
    std::uint64_t store_ret_addr_upper_next = store_ret_addr_upper;
    std::uint64_t store_ret_addr_lower_next = store_ret_addr_lower;
    std::uint64_t ret_addr_en_next = ret_addr_en;
    std::uint64_t sp_lsb_7_0_next = sp_lsb_7_0;
    std::uint64_t dst_addr_q_next = dst_addr_q;
    std::uint64_t cr_update = 0;
    std::uint64_t cr_update_en = 0;
    std::uint64_t reg_wr_data = 0;
    std::uint64_t reg_wr_sel = 0;
    std::uint64_t reg_wr_en = 0;
    std::uint64_t d_mem_addr = 0;
    std::uint64_t d_mem_data_out = 0;
    std::uint64_t d_mem_en = 0;
    std::uint64_t d_mem_rd = 0;
    std::uint64_t d_mem_wr = 0;
    std::uint64_t pc_branch = 0;
    std::uint64_t ret_addr = 0;
    std::uint64_t status_reg = 0;
    // The RTL's always @(*) block is genuinely combinational, so it is
    // evaluated twice here: once from the PRE-edge registers (what the flops
    // sample at the edge) and once from the POST-edge registers (what the
    // output ports settle to before the harness samples).
    struct R {
      std::uint64_t sr, ec1d, een1d, sa_lower, sa_upper, ra0, ra1, sp, dstq, dsel;
    };
    struct C {
      std::uint64_t reg_wr_data = 0, reg_wr_en = 0, z = 0, nz = 0, ovf = 0;
      std::uint64_t ret_addr_en_next = 0, sr_next = 0, cr_update = 0, cr_update_en = 0;
      std::uint64_t sp_update = 0, indirect = 0, mmapped = 0, dmem_data_out = 0;
      std::uint64_t dmem_rd = 0, dmem_wr = 0, dmem_en = 0, stack_addr = 0;
      std::uint64_t dst_d_mem_addr = 0, indirect_addr = 0, dmem_addr = 0;
      std::uint64_t reg_wr_sel = 0, ret_addr = 0, pc_branch = 0;
      std::uint64_t rst_lower = 0, rst_upper = 0;
    };

    auto comb = [&](const R& r) -> C {
      C c;
      const std::uint64_t src0 = reg_src0_data;
      const std::uint64_t src1 = (imm_data_vld != 0) ? (imm_data & 0xFFu) : reg_src1_data;
      const std::uint64_t op = exec_ctrl & 0xFu;
      c.rst_lower = ((op == 0xAu) && (execute_en != 0)) ? 1u : 0u;
      c.rst_upper = (((r.ec1d & 0xFu) == 0xAu) && (r.een1d != 0)) ? 1u : 0u;
      c.pc_branch = (((op == 0x8u) || (op == 0x9u)) && (execute_en != 0)) ? 1u : 0u;
      // d_mem_data_out is a wire, so it is available to the MEM_OPERATION_WR arm.
      c.dmem_data_out = (r.sa_lower != 0) ? r.ra0
                        : ((r.sa_upper != 0) ? r.ra1 : src0);

      c.sr_next = r.sr;
      if (r.een1d != 0) {
        switch (r.ec1d & 0xFu) {
          case 0x0:  // EXEC_NOP
            break;
          case 0x1:  // ALU_OPERATION_ADD
            {
              const std::uint64_t sum = (src0 + src1) & 0x1FFu;
              c.ovf = (sum >> 8) & 1u;
              c.reg_wr_data = sum & 0xFFu;
              c.z = (c.reg_wr_data == 0) ? 1u : 0u;
              c.nz = (c.reg_wr_data != 0) ? 1u : 0u;
              c.sr_next = (c.z << 3) | (c.nz << 2) | c.ovf;
              c.reg_wr_en = 1;
            }
            break;
          case 0x2:  // ALU_OPERATION_SUB
            {
              const std::uint64_t diff = (src0 - src1) & 0x1FFu;
              c.ovf = (diff >> 8) & 1u;
              c.reg_wr_data = diff & 0xFFu;
              c.z = (c.reg_wr_data == 0) ? 1u : 0u;
              c.nz = (c.reg_wr_data != 0) ? 1u : 0u;
              c.sr_next = (c.z << 3) | (c.nz << 2) | c.ovf;
              c.reg_wr_en = 1;
            }
            break;
          case 0x3:  // ALU_OPERATION_AND
          case 0x4:  // ALU_OPERATION_OR
          case 0x5:  // ALU_OPERATION_XOR
            c.reg_wr_data = ((r.ec1d & 0xFu) == 0x3u)
                                ? (src0 & src1)
                                : (((r.ec1d & 0xFu) == 0x4u) ? (src0 | src1) : (src0 ^ src1));
            c.reg_wr_data &= 0xFFu;
            c.z = (c.reg_wr_data == 0) ? 1u : 0u;
            c.nz = (c.reg_wr_data != 0) ? 1u : 0u;
            c.sr_next = (c.z << 3) | (c.nz << 2);  // {4'd0, z, nz, 2'd0}
            c.reg_wr_en = 1;
            break;
          case 0x6:  // MEM_OPERATION_RD
            switch (dst_addr & 0xFFFu) {
              case 0x000: c.mmapped = 1; c.reg_wr_data = reg0 & 0xFFu; break;
              case 0x001: c.mmapped = 1; c.reg_wr_data = reg1 & 0xFFu; break;
              case 0x002: c.mmapped = 1; c.reg_wr_data = reg2 & 0xFFu; break;
              case 0x003: c.mmapped = 1; c.reg_wr_data = reg3 & 0xFFu; break;
              case 0x004: c.mmapped = 1; c.reg_wr_data = cr & 0xFFu; break;
              case 0x005: c.mmapped = 1; c.reg_wr_data = r.sr & 0xFFu; break;
              case 0x006: c.mmapped = 1; c.reg_wr_data = r.sp & 0xFFu; break;
              case 0x007: c.mmapped = 1; c.reg_wr_data = d_mem_data_in & 0xFFu; break;
              default:    c.mmapped = 0; c.reg_wr_data = d_mem_data_in & 0xFFu; break;
            }
            c.reg_wr_en = 1;
            break;
          case 0x7:  // MEM_OPERATION_WR
            switch (dst_addr & 0xFFFu) {
              case 0x000: case 0x001: case 0x002: case 0x003:
                c.reg_wr_data = c.dmem_data_out;
                c.reg_wr_en = 1;
                c.indirect = 1;
                c.mmapped = 1;
                break;
              case 0x004:
                c.cr_update = c.dmem_data_out;
                c.cr_update_en = 1;
                c.mmapped = 1;
                break;
              case 0x005:
                c.sr_next = r.sr;
                c.mmapped = 1;
                break;
              case 0x006:
                c.sp_update = 1;
                c.mmapped = 1;
                break;
              default:
                break;
            }
            break;
          case 0xA:  // CPU_OPERATION_RET
            c.sr_next = (c.z << 3) | (c.nz << 2) | c.ovf;
            c.ret_addr_en_next = 1;
            break;
          default:
            c.sr_next = (c.z << 3) | (c.nz << 2) | c.ovf;
            break;
        }
      }

      // ---- memory access control (continuous assigns, gated by the register
      // decode above)
      c.dmem_rd = ((c.mmapped == 0) &&
                   ((((r.ec1d & 0xFu) == 0x6u) && (r.een1d != 0)) || (c.rst_upper != 0) ||
                    (c.rst_lower != 0)))
                      ? 1u : 0u;
      c.dmem_wr = ((c.mmapped == 0) &&
                   ((((r.ec1d & 0xFu) == 0x7u) && (r.een1d != 0)) || (r.sa_lower != 0) ||
                    (r.sa_upper != 0)))
                      ? 1u : 0u;
      c.dmem_en = c.dmem_rd | c.dmem_wr;

      const std::uint64_t sp_full = ((sp_msb_10_8 & 0x7u) << 8) | (r.sp & 0xFFu);
      c.stack_addr = ((r.sa_lower != 0) || (r.sa_upper != 0)) ? sp_full
                                                             : ((sp_full - 1u) & 0xFFFu);
      c.dst_d_mem_addr = (c.dmem_en != 0) ? (dst_addr & 0xFFFu) : (r.dstq & 0xFFFu);
      c.indirect_addr = (c.dst_d_mem_addr + (reg3 & 0xFFu)) & 0xFFFu;
      c.dmem_addr = ((r.sa_lower != 0) || (r.sa_upper != 0) || (c.rst_upper != 0) ||
                     (c.rst_lower != 0))
                        ? c.stack_addr
                        : ((((cr >> 5) & 1u) != 0) ? c.indirect_addr : c.dst_d_mem_addr);
      c.reg_wr_sel = (c.indirect != 0) ? (dst_addr & 0x3u) : (r.dsel & 0x3u);
      c.ret_addr = ((r.ra1 & 0xFu) << 8) | (r.ra0 & 0xFFu);
      return c;
    };

    const R pre{sr, exec_ctrl_1D, execute_en_1D, store_ret_addr_lower, store_ret_addr_upper,
                ret_addr0, ret_addr1, sp_lsb_7_0, dst_addr_q, dst_reg_wr_sel};
    const C c_pre = comb(pre);

    // ---- sequential blocks, all sampling PRE-edge values
    if (reset_ == 0) {
      store_ret_addr_upper_next = 0;
      store_ret_addr_lower_next = 0;
      ret_addr_en_next = 0;
      sp_lsb_7_0_next = 0;
      exec_ctrl_1D_next = 0;   // EXEC_NOP
      sr_next = 0;
      execute_en_1D_next = 0;
      dst_reg_wr_sel_next = 0;
    } else {
      store_ret_addr_upper_next = (latch_ret_addr != 0) ? 1u : 0u;
      store_ret_addr_lower_next = store_ret_addr_upper;
      ret_addr_en_next = c_pre.ret_addr_en_next;

      const std::uint64_t sp_incr =
          ((store_ret_addr_lower != 0) || (store_ret_addr_upper != 0)) ? 1u : 0u;
      const std::uint64_t sp_decr =
          ((c_pre.rst_upper != 0) || (c_pre.rst_lower != 0)) ? 1u : 0u;
      if (sp_incr != 0) {
        sp_lsb_7_0_next = (sp_lsb_7_0 + 1u) & 0xFFu;
      } else if (sp_decr != 0) {
        sp_lsb_7_0_next = (sp_lsb_7_0 - 1u) & 0xFFu;
      } else if (c_pre.sp_update != 0) {
        sp_lsb_7_0_next = c_pre.dmem_data_out & 0xFFu;
      } else {
        sp_lsb_7_0_next = sp_lsb_7_0;
      }

      exec_ctrl_1D_next = exec_ctrl & 0xFu;
      sr_next = c_pre.sr_next;
      execute_en_1D_next = (execute_en != 0) ? 1u : 0u;
      dst_reg_wr_sel_next = dst_reg & 0x3u;
    }

    // ret_addr0/1 have no reset.
    if (latch_ret_addr != 0) {
      ret_addr1_next = (next_addr >> 8) & 0xFu;
      ret_addr0_next = next_addr & 0xFFu;
    } else if (c_pre.rst_lower != 0) {
      ret_addr0_next = d_mem_data_in & 0xFFu;
      ret_addr1_next = ret_addr1;
    } else if (c_pre.rst_upper != 0) {
      ret_addr1_next = d_mem_data_in & 0xFu;
      ret_addr0_next = ret_addr0;
    } else {
      ret_addr0_next = ret_addr0;
      ret_addr1_next = ret_addr1;
    }

    // dst_addr_q has no reset.
    dst_addr_q_next = (c_pre.dmem_en != 0) ? (dst_addr & 0xFFFu) : dst_addr_q;

    // ---- output ports settle from the POST-edge registers
    const R post{sr_next, exec_ctrl_1D_next, execute_en_1D_next, store_ret_addr_lower_next,
                 store_ret_addr_upper_next, ret_addr0_next, ret_addr1_next, sp_lsb_7_0_next,
                 dst_addr_q_next, dst_reg_wr_sel_next};
    const C c_post = comb(post);

    status_reg = c_post.sr_next;
    pc_branch = c_post.pc_branch;
    reg_wr_data = c_post.reg_wr_data;
    reg_wr_sel = c_post.reg_wr_sel;
    reg_wr_en = c_post.reg_wr_en;
    cr_update = c_post.cr_update;
    cr_update_en = c_post.cr_update_en;
    d_mem_rd = c_post.dmem_rd;
    d_mem_wr = c_post.dmem_wr;
    d_mem_en = c_post.dmem_en;
    d_mem_data_out = c_post.dmem_data_out;
    d_mem_addr = c_post.dmem_addr;
    ret_addr = c_post.ret_addr;
    sr_ = sr_next;
    exec_ctrl_1D_ = exec_ctrl_1D_next;
    execute_en_1D_ = execute_en_1D_next;
    dst_reg_wr_sel_ = dst_reg_wr_sel_next;
    ret_addr0_ = ret_addr0_next;
    ret_addr1_ = ret_addr1_next;
    store_ret_addr_upper_ = store_ret_addr_upper_next;
    store_ret_addr_lower_ = store_ret_addr_lower_next;
    ret_addr_en_ = ret_addr_en_next;
    sp_lsb_7_0_ = sp_lsb_7_0_next;
    dst_addr_q_ = dst_addr_q_next;
    this->cr_update.write(cr_update);
    this->cr_update_en.write(cr_update_en);
    this->reg_wr_data.write(reg_wr_data);
    this->reg_wr_sel.write(reg_wr_sel);
    this->reg_wr_en.write(reg_wr_en);
    this->d_mem_addr.write(d_mem_addr);
    this->d_mem_data_out.write(d_mem_data_out);
    this->d_mem_en.write(d_mem_en);
    this->d_mem_rd.write(d_mem_rd);
    this->d_mem_wr.write(d_mem_wr);
    this->pc_branch.write(pc_branch);
    this->ret_addr.write(ret_addr);
    this->ret_addr_en.write(ret_addr_en_next);
    this->status_reg.write(status_reg);
  }

  std::uint64_t sr_ = 0;
  std::uint64_t exec_ctrl_1D_ = 0;
  std::uint64_t execute_en_1D_ = 0;
  std::uint64_t dst_reg_wr_sel_ = 0;
  std::uint64_t ret_addr0_ = 0;
  std::uint64_t ret_addr1_ = 0;
  std::uint64_t store_ret_addr_upper_ = 0;
  std::uint64_t store_ret_addr_lower_ = 0;
  std::uint64_t ret_addr_en_ = 0;
  std::uint64_t sp_lsb_7_0_ = 0;
  std::uint64_t dst_addr_q_ = 0;
};

}  // namespace noobs_cpu_execute
}  // namespace cbb_sc
