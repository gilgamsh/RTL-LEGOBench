// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `noobs_cpu_idecode`.
//
// RTL:      benchmark/library/rtl/noobs_cpu_idecode.v (module `idecode`)
// Contract: none covers this module. Recorded in pair.json.
//
// Architecture-level companion: the instruction-decode *contract*, derived from
// the ISA encoding in noobs_cpu_defines.vh rather than from the RTL's case tree.
// It answers "what should this opcode decode to", which is the independent
// oracle the cycle model is checked against on the non-immediate path.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "noobs_cpu_idecode_params.h"

namespace cbb_sc {
namespace noobs_cpu_idecode {

struct DecodeRequest {
  std::uint32_t inst = 0;
  std::uint32_t cr = 0;
  std::uint32_t sr = 0;
};

struct DecodeResponse {
  std::uint32_t ctrl = kExecNop;
  std::uint32_t src0 = 0;
  bool src0_en = false;
  std::uint32_t src1 = 0;
  bool src1_en = false;
  std::uint32_t dst = 0;
  bool imm_val_vld = false;
  bool enters_imm_mode = false;
  bool halt = false;
  std::uint32_t cr = 0;
};

inline std::ostream& operator<<(std::ostream& os, const DecodeRequest& request) {
  return os << "DecodeRequest{inst=0x" << std::hex << request.inst << ",cr=0x"
            << request.cr << ",sr=0x" << request.sr << std::dec << "}";
}

inline std::ostream& operator<<(std::ostream& os, const DecodeResponse& response) {
  return os << "DecodeResponse{ctrl=" << response.ctrl << ",src0=" << response.src0
            << "/" << response.src0_en << ",src1=" << response.src1 << "/"
            << response.src1_en << ",dst=" << response.dst
            << ",enters_imm=" << response.enters_imm_mode << "}";
}

// The branch condition the JMP/CALL group uses. Two control-register bits
// select the test; both clear means unconditional.
inline bool branch_taken(std::uint32_t cr, std::uint32_t sr) {
  const bool bcz = (cr & kCrBcz) != 0;
  const bool bcnz = (cr & kCrBcnz) != 0;
  if (bcz && bcnz) {
    return (sr & kSrOvf) != 0;
  }
  if (bcz && !bcnz) {
    return (sr & kSrZ) != 0;
  }
  if (bcnz && !bcz) {
    return (sr & kSrNz) != 0;
  }
  return true;  // unconditional
}

template <typename P = Params>
struct IdecodeContractView {
  // Decodes one instruction on the non-immediate path, as the ISA specifies.
  static DecodeResponse apply(const DecodeRequest& request) {
    DecodeResponse response;
    response.cr = request.cr;
    const std::uint32_t inst = request.inst & 0xFFu;
    // The RTL sets imm_mode from IS_IMM on *every* instruction, not just the
    // ALU/LD/ST groups, so JMP/CALL (whose encodings have bit 4 set) are
    // two-byte instructions too.
    response.enters_imm_mode = is_imm(inst) != 0;
    switch (base_op(inst)) {
      case kBaseMcCtrlUsr: {
        switch (mc_usr_op(inst)) {
          case kMcMisc: {
            switch (inst & 0x7u) {
              case kMiscNop:
                response.ctrl = kExecNop;
                break;
              case kMiscRet:
                response.ctrl = kOpRet;
                break;
              case kMiscHalt:
                response.halt = true;
                break;
              case kMiscSetBcz:
                response.ctrl = kExecNop;
                response.cr |= kCrBcz;
                break;
              case kMiscSetBcnz:
                response.ctrl = kExecNop;
                response.cr |= kCrBcnz;
                break;
              case kMiscClrBc:
                response.ctrl = kExecNop;
                response.cr &= ~(kCrBcz | kCrBcnz);
                break;
              case kMiscSetAdrMode:
                response.ctrl = kExecNop;
                response.cr |= kCrAdrMode;
                break;
              case kMiscRstAdrMode:
                response.ctrl = kExecNop;
                response.cr &= ~kCrAdrMode;
                break;
              default:
                break;
            }
            break;
          }
          case kMcUsr:
            break;  // unimplemented; the RTL asserts
          case kMcJmp:
            response.ctrl = branch_taken(request.cr, request.sr) ? kOpJmp : kExecNop;
            break;
          case kMcCall:
            response.ctrl = branch_taken(request.cr, request.sr) ? kOpCall : kExecNop;
            break;
          default:
            break;
        }
        break;
      }
      case kBaseAdd:
      case kBaseSub:
      case kBaseAnd:
      case kBaseOr:
      case kBaseXor: {
        const std::uint32_t op = base_op(inst);
        response.ctrl = (op == kBaseAdd)   ? kAluAdd
                        : (op == kBaseSub) ? kAluSub
                        : (op == kBaseAnd) ? kAluAnd
                        : (op == kBaseOr)  ? kAluOr
                                           : kAluXor;
        response.src0 = reg_ptr0(inst);
        response.src0_en = true;
        response.dst = reg_ptr1(inst);
        if (!response.enters_imm_mode) {
          response.src1 = reg_ptr1(inst);
          response.src1_en = true;
        }
        break;
      }
      case kBaseLd:
        response.ctrl = kMemRd;
        response.dst = ld_st_reg_ptr(inst);
        response.enters_imm_mode = true;  // LOAD always takes an address byte
        break;
      case kBaseSt:
        response.ctrl = kMemWr;
        response.src0 = ld_st_reg_ptr(inst);
        response.src0_en = true;
        response.enters_imm_mode = true;  // STORE always takes an address byte
        break;
      default:
        break;
    }
    return response;
  }
};

}  // namespace noobs_cpu_idecode
}  // namespace cbb_sc
