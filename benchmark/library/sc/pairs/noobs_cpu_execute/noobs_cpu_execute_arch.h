// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `noobs_cpu_execute`.
//
// RTL: benchmark/library/rtl/noobs_cpu_defines.vh
// Contract: contracts/noobs_cpu.json
//
// noobs_cpu execute unit.  `reset_` is a synchronous active-low reset and
// the RTL uses `if(!reset_)` in each flop block.  The RTL's always @(*)
// block is modelled twice per cycle (pre- and post-edge registers) because
// the output ports are combinational functions of the registers, while the
// flops sample the same block one edge earlier.
// The `ifndef SYNTHESIS `$display debug blocks are omitted (DEBUG_PRINT is
// 0 in noobs_cpu_defines.vh).  The defines header and noobs_cpu_asserts.v
// are listed in `rtl` because the RTL uses ASSERT_NO_X without including
// them itself.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_execute_params.h"

namespace cbb_sc {
namespace noobs_cpu_execute {

struct Request {
  std::uint64_t reset_ = 0;
  std::uint64_t cycle_counter = 0;
  std::uint64_t print_en = 0;
  std::uint64_t latch_ret_addr = 0;
  std::uint64_t sp_msb_10_8 = 0;
  std::uint64_t reg0 = 0;
  std::uint64_t reg1 = 0;
  std::uint64_t reg2 = 0;
  std::uint64_t reg3 = 0;
  std::uint64_t cr = 0;
  std::uint64_t next_addr = 0;
  std::uint64_t execute_en = 0;
  std::uint64_t reg_src0_data = 0;
  std::uint64_t reg_src1_data = 0;
  std::uint64_t imm_data = 0;
  std::uint64_t imm_data_vld = 0;
  std::uint64_t dst_reg = 0;
  std::uint64_t dst_addr = 0;
  std::uint64_t exec_ctrl = 0;
  std::uint64_t d_mem_data_in = 0;
};

struct Response {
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
  std::uint64_t ret_addr_en = 0;
  std::uint64_t status_reg = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t sr = 0;
  std::uint64_t exec_ctrl_1D = 0;
  std::uint64_t execute_en_1D = 0;
  std::uint64_t dst_reg_wr_sel = 0;
  std::uint64_t ret_addr0 = 0;
  std::uint64_t ret_addr1 = 0;
  std::uint64_t store_ret_addr_upper = 0;
  std::uint64_t store_ret_addr_lower = 0;
  std::uint64_t ret_addr_en = 0;
  std::uint64_t sp_lsb_7_0 = 0;
  std::uint64_t dst_addr_q = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "reset_=" << rq.reset_
     << "," "cycle_counter=" << rq.cycle_counter
     << "," "print_en=" << rq.print_en
     << "," "latch_ret_addr=" << rq.latch_ret_addr
     << "," "sp_msb_10_8=" << rq.sp_msb_10_8
     << "," "reg0=" << rq.reg0
     << "," "reg1=" << rq.reg1
     << "," "reg2=" << rq.reg2
     << "," "reg3=" << rq.reg3
     << "," "cr=" << rq.cr
     << "," "next_addr=" << rq.next_addr
     << "," "execute_en=" << rq.execute_en
     << "," "reg_src0_data=" << rq.reg_src0_data
     << "," "reg_src1_data=" << rq.reg_src1_data
     << "," "imm_data=" << rq.imm_data
     << "," "imm_data_vld=" << rq.imm_data_vld
     << "," "dst_reg=" << rq.dst_reg
     << "," "dst_addr=" << rq.dst_addr
     << "," "exec_ctrl=" << rq.exec_ctrl
     << "," "d_mem_data_in=" << rq.d_mem_data_in
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "cr_update=" << rsp.cr_update
     << "," "cr_update_en=" << rsp.cr_update_en
     << "," "reg_wr_data=" << rsp.reg_wr_data
     << "," "reg_wr_sel=" << rsp.reg_wr_sel
     << "," "reg_wr_en=" << rsp.reg_wr_en
     << "," "d_mem_addr=" << rsp.d_mem_addr
     << "," "d_mem_data_out=" << rsp.d_mem_data_out
     << "," "d_mem_en=" << rsp.d_mem_en
     << "," "d_mem_rd=" << rsp.d_mem_rd
     << "," "d_mem_wr=" << rsp.d_mem_wr
     << "," "pc_branch=" << rsp.pc_branch
     << "," "ret_addr=" << rsp.ret_addr
     << "," "ret_addr_en=" << rsp.ret_addr_en
     << "," "status_reg=" << rsp.status_reg
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct ExecuteContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t reset_ = rq.reset_;
    const std::uint64_t cycle_counter = rq.cycle_counter;
    const std::uint64_t print_en = rq.print_en;
    const std::uint64_t latch_ret_addr = rq.latch_ret_addr;
    const std::uint64_t sp_msb_10_8 = rq.sp_msb_10_8;
    const std::uint64_t reg0 = rq.reg0;
    const std::uint64_t reg1 = rq.reg1;
    const std::uint64_t reg2 = rq.reg2;
    const std::uint64_t reg3 = rq.reg3;
    const std::uint64_t cr = rq.cr;
    const std::uint64_t next_addr = rq.next_addr;
    const std::uint64_t execute_en = rq.execute_en;
    const std::uint64_t reg_src0_data = rq.reg_src0_data;
    const std::uint64_t reg_src1_data = rq.reg_src1_data;
    const std::uint64_t imm_data = rq.imm_data;
    const std::uint64_t imm_data_vld = rq.imm_data_vld;
    const std::uint64_t dst_reg = rq.dst_reg;
    const std::uint64_t dst_addr = rq.dst_addr;
    const std::uint64_t exec_ctrl = rq.exec_ctrl;
    const std::uint64_t d_mem_data_in = rq.d_mem_data_in;
    const std::uint64_t sr = st.sr;
    const std::uint64_t exec_ctrl_1D = st.exec_ctrl_1D;
    const std::uint64_t execute_en_1D = st.execute_en_1D;
    const std::uint64_t dst_reg_wr_sel = st.dst_reg_wr_sel;
    const std::uint64_t ret_addr0 = st.ret_addr0;
    const std::uint64_t ret_addr1 = st.ret_addr1;
    const std::uint64_t store_ret_addr_upper = st.store_ret_addr_upper;
    const std::uint64_t store_ret_addr_lower = st.store_ret_addr_lower;
    const std::uint64_t ret_addr_en = st.ret_addr_en;
    const std::uint64_t sp_lsb_7_0 = st.sp_lsb_7_0;
    const std::uint64_t dst_addr_q = st.dst_addr_q;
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
    st.sr = sr_next;
    st.exec_ctrl_1D = exec_ctrl_1D_next;
    st.execute_en_1D = execute_en_1D_next;
    st.dst_reg_wr_sel = dst_reg_wr_sel_next;
    st.ret_addr0 = ret_addr0_next;
    st.ret_addr1 = ret_addr1_next;
    st.store_ret_addr_upper = store_ret_addr_upper_next;
    st.store_ret_addr_lower = store_ret_addr_lower_next;
    st.ret_addr_en = ret_addr_en_next;
    st.sp_lsb_7_0 = sp_lsb_7_0_next;
    st.dst_addr_q = dst_addr_q_next;
    Response rsp;
    rsp.cr_update = cr_update;
    rsp.cr_update_en = cr_update_en;
    rsp.reg_wr_data = reg_wr_data;
    rsp.reg_wr_sel = reg_wr_sel;
    rsp.reg_wr_en = reg_wr_en;
    rsp.d_mem_addr = d_mem_addr;
    rsp.d_mem_data_out = d_mem_data_out;
    rsp.d_mem_en = d_mem_en;
    rsp.d_mem_rd = d_mem_rd;
    rsp.d_mem_wr = d_mem_wr;
    rsp.pc_branch = pc_branch;
    rsp.ret_addr = ret_addr;
    rsp.ret_addr_en = ret_addr_en_next;
    rsp.status_reg = status_reg;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ExecuteArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(ExecuteArch);
  explicit ExecuteArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = ExecuteContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace noobs_cpu_execute
}  // namespace cbb_sc
