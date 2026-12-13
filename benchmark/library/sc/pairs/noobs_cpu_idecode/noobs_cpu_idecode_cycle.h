// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `noobs_cpu_idecode`.
//
// RTL: benchmark/library/rtl/noobs_cpu_idecode.v (module `idecode`)
//
// Cycle-accurate companion. This is a direct transcription of the RTL's retimer
// register block and its single `always @(*)` decode block, including:
//
//   * the two-cycle immediate mode: an instruction that sets `imm_mode_next`
//     causes the *next* instruction byte to be consumed as the immediate, and
//     the immediate path decodes from the registered `prev_inst`;
//   * `curr_inst` being forced to OP_CODE_NOP while a return is restoring state
//     or while `idecode_en` is low;
//   * the three-cycle `ret_op_restore_ongoing` suppression that forces curr_inst
//     to NOP after a RET (it is RET, not CALL, that feeds this pipeline);
//   * `halted` being sticky (`halted <= halted_next | halted`);
//   * `exec_src0_reg`/`exec_src1_reg` keeping their previous values on the
//     immediate path (they are not cleared by the defaults, only their rd_en);
//   * synchronous reset (sampled inside the clocked block), unlike most modules
//     in this library.
//
// The RTL's combinational block is `always @(*)`, so after the edge the outputs
// that are *not* registered (`tgt_addr`, `decode2exec_latch_ret_addr`) are
// recomputed from the new register values. `eval()` does the same: compute,
// latch, recompute, drive.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_idecode_params.h"

namespace cbb_sc {
namespace noobs_cpu_idecode {

// The decoder's registers.
struct IdecodeState {
  bool imm_mode = false;
  std::uint32_t prev_inst = 0;
  std::uint32_t exec_ctrl = kExecNop;
  bool fetch_en = true;
  std::uint32_t exec_addr = 0;
  std::uint32_t exec_src0_reg = 0;
  bool exec_src0_reg_rd_en = false;
  std::uint32_t exec_src1_reg = 0;
  bool exec_src1_reg_rd_en = false;
  std::uint32_t exec_dst_reg = 0;
  std::uint32_t exec_imm_val = 0;
  bool exec_imm_val_vld = false;
  bool exec_en = false;
  bool halted = false;
  std::uint32_t cr = kCrSpInitMsb;
  bool func_ret = false;
  bool func_ret_q = false;
  bool ret_ongoing_q = false;
  bool ret_ongoing_qq = false;
};

// Inputs sampled by the combinational block.
struct IdecodeInputs {
  bool idecode_en = false;
  std::uint32_t inst_i = 0;
  std::uint32_t sr = 0;
  std::uint32_t cr_update = 0;
  bool cr_update_en = false;
};

// Combinational results: the `*_next` values plus the unregistered outputs.
struct IdecodeComb {
  bool imm_mode_next = false;
  bool fetch_en_next = true;
  std::uint32_t exec_addr_next = 0;
  std::uint32_t exec_src0_reg_next = 0;
  bool exec_src0_reg_rd_en_next = false;
  std::uint32_t exec_src1_reg_next = 0;
  bool exec_src1_reg_rd_en_next = false;
  std::uint32_t exec_dst_reg_next = 0;
  std::uint32_t exec_ctrl_next = kExecNop;
  std::uint32_t exec_imm_val_next = 0;
  bool exec_imm_val_vld_next = false;
  bool exec_en_next = false;
  bool halted_next = false;
  std::uint32_t cr_next = 0;
  bool fatal_err = false;
  bool unimplemented_err = false;
  bool func_ret_next = false;

  // Unregistered outputs.
  std::uint32_t curr_inst = kOpCodeNop;
  bool ret_op_restore_ongoing = false;
  std::uint32_t tgt_addr = 0;
  std::uint32_t sp_msb_10_8 = 0;
  bool decode2ifetch_en = false;
  bool decode2exec_en = false;
  bool decode2exec_latch_ret_addr = false;
};

inline void idecode_compute_comb(const IdecodeState& s, const IdecodeInputs& in,
                                 IdecodeComb& c) {
  // --- combinational signals that the decode itself reads ---
  c.ret_op_restore_ongoing = s.func_ret || s.func_ret_q;
  c.curr_inst =
      (c.ret_op_restore_ongoing || s.ret_ongoing_q || s.ret_ongoing_qq ||
       !in.idecode_en)
          ? kOpCodeNop
          : (in.inst_i & 0xFFu);

  // --- defaults (the RTL's "initialize all variables to avoid latch") ---
  c.imm_mode_next = s.imm_mode;
  c.fetch_en_next = s.fetch_en;
  c.exec_addr_next = s.exec_addr;
  c.exec_src0_reg_next = s.exec_src0_reg;
  c.exec_src0_reg_rd_en_next = false;
  c.exec_src1_reg_next = s.exec_src1_reg;
  c.exec_src1_reg_rd_en_next = false;
  c.exec_dst_reg_next = s.exec_dst_reg;
  c.exec_ctrl_next = s.exec_ctrl;
  c.exec_imm_val_next = s.exec_imm_val;
  c.exec_imm_val_vld_next = s.exec_imm_val_vld;
  c.halted_next = false;
  c.fatal_err = false;
  c.unimplemented_err = false;
  c.cr_next = in.cr_update_en ? (in.cr_update & 0xFFu) : s.cr;
  c.exec_en_next = false;

  if (in.idecode_en) {
    if (s.imm_mode) {
      // --- immediate cycle: decode the byte, using prev_inst as the opcode ---
      c.exec_imm_val_vld_next = true;
      c.imm_mode_next = false;
      c.exec_en_next = false;
      c.exec_ctrl_next = kExecNop;
      switch (base_op(s.prev_inst)) {
        case kBaseMcCtrlUsr: {
          switch (mc_usr_op(s.prev_inst)) {
            case kMcJmp:
            case kMcCall:
              c.exec_addr_next = ((s.prev_inst & 0x7u) << 8) | c.curr_inst;
              c.fetch_en_next = true;
              break;
            default:
              c.fatal_err = true;
              break;
          }
          c.exec_imm_val_next = c.curr_inst;
          break;
        }
        case kBaseAdd:
        case kBaseSub:
        case kBaseAnd:
        case kBaseOr:
        case kBaseXor:
          c.exec_imm_val_next = c.curr_inst;
          break;
        case kBaseLd:
        case kBaseSt:
          c.exec_addr_next = ((s.prev_inst & 0x7u) << 8) | c.curr_inst;
          break;
        default:
          c.fatal_err = true;
          break;
      }
    } else {
      // --- normal decode ---
      c.imm_mode_next = is_imm(c.curr_inst) != 0;
      c.exec_imm_val_vld_next = false;
      switch (base_op(c.curr_inst)) {
        case kBaseMcCtrlUsr: {
          switch (mc_usr_op(c.curr_inst)) {
            case kMcMisc: {
              switch (c.curr_inst & 0x7u) {
                case kMiscNop:
                  c.exec_ctrl_next = kExecNop;
                  break;
                case kMiscRet:
                  c.exec_ctrl_next = kOpRet;
                  c.fetch_en_next = true;
                  break;
                case kMiscHalt:
                  // RTL sets fetch_en/halted but leaves exec_ctrl unchanged.
                  c.fetch_en_next = false;
                  c.halted_next = true;
                  break;
                case kMiscSetBcz:
                  c.exec_ctrl_next = kExecNop;
                  c.cr_next |= kCrBcz;
                  break;
                case kMiscSetBcnz:
                  c.exec_ctrl_next = kExecNop;
                  c.cr_next |= kCrBcnz;
                  break;
                case kMiscClrBc:
                  c.exec_ctrl_next = kExecNop;
                  c.cr_next &= ~(kCrBcz | kCrBcnz);
                  break;
                case kMiscSetAdrMode:
                  c.exec_ctrl_next = kExecNop;
                  c.cr_next = (c.cr_next & ~kCrAdrMode) | kCrAdrMode;
                  break;
                case kMiscRstAdrMode:
                  c.exec_ctrl_next = kExecNop;
                  c.cr_next &= ~kCrAdrMode;
                  break;
                default:
                  c.fatal_err = true;
                  break;
              }
              break;
            }
            case kMcUsr:
              c.exec_ctrl_next = kExecNop;
              c.unimplemented_err = true;
              break;
            case kMcJmp:
            case kMcCall: {
              const bool bcz = (c.cr_next & kCrBcz) != 0;
              const bool bcnz = (c.cr_next & kCrBcnz) != 0;
              const bool ovf_test =
                  ((c.cr_next & (kCrBcz | kCrBcnz)) == (kCrBcz | kCrBcnz)) &&
                  ((in.sr & kSrOvf) != 0);
              const bool zero_test = bcz && ((in.sr & kSrZ) != 0) && !bcnz;
              const bool nz_test = bcnz && ((in.sr & kSrNz) != 0) && !bcz;
              const bool unconditional = !(c.cr_next & (kCrBcz | kCrBcnz));
              c.exec_ctrl_next =
                  (ovf_test || zero_test || nz_test || unconditional)
                      ? ((mc_usr_op(c.curr_inst) == kMcJmp) ? kOpJmp : kOpCall)
                      : kExecNop;
              break;
            }
            default:
              c.fatal_err = true;
              break;
          }
          break;
        }
        case kBaseAdd:
        case kBaseSub:
        case kBaseAnd:
        case kBaseOr:
        case kBaseXor: {
          const std::uint32_t op = base_op(c.curr_inst);
          c.exec_ctrl_next = (op == kBaseAdd)   ? kAluAdd
                             : (op == kBaseSub) ? kAluSub
                             : (op == kBaseAnd) ? kAluAnd
                             : (op == kBaseOr)  ? kAluOr
                                                : kAluXor;
          c.exec_src0_reg_next = reg_ptr0(c.curr_inst);
          c.exec_src0_reg_rd_en_next = true;
          c.exec_dst_reg_next = reg_ptr1(c.curr_inst);
          if (!c.imm_mode_next) {
            c.exec_src1_reg_next = reg_ptr1(c.curr_inst);
            c.exec_src1_reg_rd_en_next = true;
          }
          break;
        }
        case kBaseLd:
          c.exec_ctrl_next = kMemRd;
          c.exec_dst_reg_next = ld_st_reg_ptr(c.curr_inst);
          c.imm_mode_next = true;
          break;
        case kBaseSt:
          c.exec_ctrl_next = kMemWr;
          c.exec_src0_reg_next = ld_st_reg_ptr(c.curr_inst);
          c.exec_src0_reg_rd_en_next = true;
          c.imm_mode_next = true;
          break;
        default:
          c.fatal_err = true;
          break;
      }
      c.exec_en_next = true;
    }
  } else {
    c.exec_en_next = false;
  }

  // --- combinational outputs derived from the results above ---
  // RTL: func_ret_next is driven by CPU_OPERATION_RET, not CALL.
  c.func_ret_next = in.idecode_en && (c.exec_ctrl_next == kOpRet);
  c.tgt_addr = c.exec_addr_next & 0xFFFu;
  c.sp_msb_10_8 = (s.cr >> 2) & 0x7u;
  c.decode2ifetch_en = s.fetch_en && !s.halted && !c.ret_op_restore_ongoing;
  c.decode2exec_en = s.exec_en && !s.halted;
  c.decode2exec_latch_ret_addr = (c.exec_ctrl_next == kOpCall);
}

inline void idecode_reset(IdecodeState& s) {
  s = IdecodeState{};
}

inline void idecode_update(IdecodeState& s, const IdecodeComb& c) {
  s.imm_mode = c.imm_mode_next;
  s.prev_inst = c.curr_inst;
  s.exec_ctrl = c.exec_ctrl_next;
  s.exec_addr = c.exec_addr_next;
  s.fetch_en = c.fetch_en_next;
  s.exec_src0_reg = c.exec_src0_reg_next;
  s.exec_src0_reg_rd_en = c.exec_src0_reg_rd_en_next;
  s.exec_src1_reg = c.exec_src1_reg_next;
  s.exec_src1_reg_rd_en = c.exec_src1_reg_rd_en_next;
  s.exec_dst_reg = c.exec_dst_reg_next;
  s.exec_imm_val = c.exec_imm_val_next;
  s.exec_imm_val_vld = c.exec_imm_val_vld_next;
  s.exec_en = c.exec_en_next;
  s.halted = c.halted_next || s.halted;  // sticky
  s.cr = c.cr_next & 0xFFu;
  // The RTL's two auxiliary shift registers must read their pre-edge sources.
  s.func_ret_q = s.func_ret;
  s.func_ret = c.func_ret_next;
  s.ret_ongoing_qq = s.ret_ongoing_q;
  s.ret_ongoing_q = c.ret_op_restore_ongoing;
}

template <typename P = Params>
class IdecodeCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset_"};
  sc_core::sc_in<bool> idecode_en{"idecode_en"};
  sc_core::sc_in<std::uint64_t> inst_i{"inst_i"};
  sc_core::sc_in<std::uint64_t> sr{"sr"};
  sc_core::sc_in<std::uint64_t> cr_update{"cr_update"};
  sc_core::sc_in<bool> cr_update_en{"cr_update_en"};
  sc_core::sc_out<std::uint64_t> exec_ctrl{"exec_ctrl"};
  sc_core::sc_out<std::uint64_t> exec_src0_reg{"exec_src0_reg"};
  sc_core::sc_out<bool> exec_src0_reg_rd_en{"exec_src0_reg_rd_en"};
  sc_core::sc_out<std::uint64_t> exec_src1_reg{"exec_src1_reg"};
  sc_core::sc_out<bool> exec_src1_reg_rd_en{"exec_src1_reg_rd_en"};
  sc_core::sc_out<std::uint64_t> exec_dst_reg{"exec_dst_reg"};
  sc_core::sc_out<std::uint64_t> exec_addr{"exec_addr"};
  sc_core::sc_out<std::uint64_t> exec_imm_val{"exec_imm_val"};
  sc_core::sc_out<bool> exec_imm_val_vld{"exec_imm_val_vld"};
  sc_core::sc_out<bool> decode2ifetch_en{"decode2ifetch_en"};
  sc_core::sc_out<bool> decode2exec_en{"decode2exec_en"};
  sc_core::sc_out<bool> decode2exec_latch_ret_addr{"decode2exec_latch_ret_addr"};
  sc_core::sc_out<std::uint64_t> tgt_addr{"tgt_addr"};
  sc_core::sc_out<std::uint64_t> sp_msb_10_8{"sp_msb_10_8"};
  sc_core::sc_out<std::uint64_t> cr{"cr"};

  SC_HAS_PROCESS(IdecodeCycle);
  explicit IdecodeCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    IdecodeInputs in;
    in.idecode_en = idecode_en.read();
    in.inst_i = static_cast<std::uint32_t>(inst_i.read());
    in.sr = static_cast<std::uint32_t>(sr.read());
    in.cr_update = static_cast<std::uint32_t>(cr_update.read());
    in.cr_update_en = cr_update_en.read();

    if (!reset.read()) {
      idecode_reset(state_);
    } else {
      idecode_compute_comb(state_, in, comb_);  // pre-edge values latch
      idecode_update(state_, comb_);
    }
    // `always @(*)` re-evaluates after the edge, so the unregistered outputs
    // must be driven from the post-edge registers.
    idecode_compute_comb(state_, in, comb_);
    drive();
  }

  void drive() {
    exec_ctrl.write(state_.exec_ctrl);
    exec_src0_reg.write(state_.exec_src0_reg);
    exec_src0_reg_rd_en.write(state_.exec_src0_reg_rd_en);
    exec_src1_reg.write(state_.exec_src1_reg);
    exec_src1_reg_rd_en.write(state_.exec_src1_reg_rd_en);
    exec_dst_reg.write(state_.exec_dst_reg);
    exec_addr.write(state_.exec_addr);
    exec_imm_val.write(state_.exec_imm_val);
    exec_imm_val_vld.write(state_.exec_imm_val_vld);
    decode2ifetch_en.write(comb_.decode2ifetch_en);
    decode2exec_en.write(comb_.decode2exec_en);
    decode2exec_latch_ret_addr.write(comb_.decode2exec_latch_ret_addr);
    tgt_addr.write(comb_.tgt_addr);
    sp_msb_10_8.write(comb_.sp_msb_10_8);
    cr.write(state_.cr);
  }

  IdecodeState state_{};
  IdecodeComb comb_{};
};

}  // namespace noobs_cpu_idecode
}  // namespace cbb_sc
