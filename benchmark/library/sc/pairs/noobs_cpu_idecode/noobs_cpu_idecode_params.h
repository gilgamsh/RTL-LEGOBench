// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Parameterization and instruction encodings shared by both companions of the
// `noobs_cpu_idecode` pair.
//
// Source of truth: benchmark/library/rtl/noobs_cpu_defines.vh. The constants
// below are transcribed from that header; `noobs_cpu_defines.vh` is part of the
// frozen RTL and is listed in pair.json.
#pragma once

#include <cstdint>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace noobs_cpu_idecode {

// Field extractors, from noobs_cpu_defines.vh.
inline std::uint32_t base_op(std::uint32_t inst) { return (inst >> 5) & 0x7u; }
inline std::uint32_t mc_usr_op(std::uint32_t inst) { return (inst >> 3) & 0x3u; }
inline std::uint32_t is_imm(std::uint32_t inst) { return (inst >> 4) & 0x1u; }
inline std::uint32_t reg_ptr0(std::uint32_t inst) { return inst & 0x3u; }
inline std::uint32_t reg_ptr1(std::uint32_t inst) { return (inst >> 2) & 0x3u; }
inline std::uint32_t ld_st_reg_ptr(std::uint32_t inst) { return (inst >> 3) & 0x3u; }

// Base operations.
inline constexpr std::uint32_t kBaseMcCtrlUsr = 0;
inline constexpr std::uint32_t kBaseAdd = 1;
inline constexpr std::uint32_t kBaseSub = 2;
inline constexpr std::uint32_t kBaseAnd = 3;
inline constexpr std::uint32_t kBaseOr = 4;
inline constexpr std::uint32_t kBaseXor = 5;
inline constexpr std::uint32_t kBaseLd = 6;
inline constexpr std::uint32_t kBaseSt = 7;

// Machine-control sub-operations.
inline constexpr std::uint32_t kMcMisc = 0;
inline constexpr std::uint32_t kMcUsr = 1;
inline constexpr std::uint32_t kMcJmp = 2;
inline constexpr std::uint32_t kMcCall = 3;

// MISC sub-operations.
inline constexpr std::uint32_t kMiscNop = 0;
inline constexpr std::uint32_t kMiscRet = 1;
inline constexpr std::uint32_t kMiscHalt = 2;
inline constexpr std::uint32_t kMiscSetBcz = 3;
inline constexpr std::uint32_t kMiscSetBcnz = 4;
inline constexpr std::uint32_t kMiscClrBc = 5;
inline constexpr std::uint32_t kMiscSetAdrMode = 6;
inline constexpr std::uint32_t kMiscRstAdrMode = 7;

// Execute control codes.
inline constexpr std::uint32_t kExecNop = 0x0;
inline constexpr std::uint32_t kAluAdd = 0x1;
inline constexpr std::uint32_t kAluSub = 0x2;
inline constexpr std::uint32_t kAluAnd = 0x3;
inline constexpr std::uint32_t kAluOr = 0x4;
inline constexpr std::uint32_t kAluXor = 0x5;
inline constexpr std::uint32_t kMemRd = 0x6;
inline constexpr std::uint32_t kMemWr = 0x7;
inline constexpr std::uint32_t kOpJmp = 0x8;
inline constexpr std::uint32_t kOpCall = 0x9;
inline constexpr std::uint32_t kOpRet = 0xA;

// Control-register bits.
inline constexpr std::uint32_t kCrBcnz = 0x02;
inline constexpr std::uint32_t kCrBcz = 0x01;
inline constexpr std::uint32_t kCrAdrMode = 0x20;
inline constexpr std::uint32_t kCrSpInitMsb = 0x1C;

// Status-register bits.
inline constexpr std::uint32_t kSrOvf = 0x01;
inline constexpr std::uint32_t kSrStOvf = 0x02;
inline constexpr std::uint32_t kSrNz = 0x04;
inline constexpr std::uint32_t kSrZ = 0x08;
inline constexpr std::uint32_t kSrITrp = 0x10;

// The decoder substitutes this for inst_i while a return is restoring state.
inline constexpr std::uint32_t kOpCodeNop = 0;

struct Params {
  static constexpr int kInstBits = 8;
  static constexpr int kAddrBits = 12;
  static constexpr int kRegPtrBits = 2;
  static constexpr int kCtrlBits = 4;
  static constexpr std::uint64_t kInstMask = mask_of(kInstBits);
  static constexpr std::uint64_t kAddrMask = mask_of(kAddrBits);
  static constexpr std::uint64_t kByteMask = mask_of(8);
  static constexpr std::uint64_t kCtrlMask = mask_of(kCtrlBits);
  static constexpr std::uint64_t kRegPtrMask = mask_of(kRegPtrBits);
};

// Instruction values that drive the RTL's own `ASSERT_NEVER` for
// `unimplemented_err` and therefore end a simulation: the USR sub-operation of
// the machine-control group. Recorded in pair.json; excluded from stimulus.
inline bool triggers_usr_assert(std::uint32_t inst) {
  return base_op(inst) == kBaseMcCtrlUsr && mc_usr_op(inst) == kMcUsr;
}

}  // namespace noobs_cpu_idecode
}  // namespace cbb_sc
