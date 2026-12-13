// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `rvx_core`.
//
// RTL:      benchmark/library/rtl/rvx_core.sv
// Contract: benchmark/library/contracts/rvx_0004.json
//
// Architectural companion: an RV32I machine-mode interpreter that retires one
// instruction per transaction against a flat memory array.  It models no bus,
// no pipeline and no clock; it exists to be an *independent* oracle for the
// architectural end state (PC, x1..x31, the trap CSRs and memory) that M_P is
// compared against at every program checkpoint.
//
// It is deliberately written as an instruction-set reference rather than as a
// second transcription of the RTL, but it does reproduce the RTL's observable
// quirks, because those are what the RTL actually does:
//
//   * `integer_file_write_request` covers lui/auipc/jal/jalr/op/op-imm/load/
//     csr, so an *illegal* op, op-imm, jalr or load still retires its rd while
//     also raising the exception.  For an illegal load the written value is the
//     bus read data, which for a single-cycle fetch is the instruction word
//     itself;
//   * a trapping load or store performs no memory access, and a trapping legal
//     load is blocked by `load_pending` from writing rd, while every other
//     trapping instruction is not;
//   * `ecall` uses exception code 11, the same code as an external interrupt,
//     so the RTL asserts `irq_external_response` while servicing an ecall;
//   * mtvec vectored mode is decoded from mtvec[1:0] == 2'b01.
#pragma once

#include <array>
#include <cstdint>

#include "rvx_core_params.h"

namespace cbb_sc {
namespace rvx_core {

// Interrupt sources as the hart samples them.  An untimed model has no edge to
// latch mip on, so these are applied immediately; the pair's stimulus holds
// each source across several instructions, so the missing register delay is not
// observable in the architectural state (see pair.json).
struct ArchInputs {
  bool irq_external = false;
  bool irq_timer = false;
  bool irq_software = false;
  std::uint16_t irq_fast = 0;
  std::uint64_t rtc = 0;
};

template <typename P = Params>
class RvxCoreArch {
 public:
  RvxMemory mem;

  std::uint32_t pc = P::kBootAddress;
  std::array<std::uint32_t, 32> x{};

  bool mstatus_mie = false;
  bool mstatus_mpie = true;
  std::uint16_t mie_mfie = 0;
  bool mie_meie = false;
  bool mie_mtie = false;
  bool mie_msie = false;
  std::uint16_t mip_mfip = 0;
  bool mip_meip = false;
  bool mip_mtip = false;
  bool mip_msip = false;
  std::uint32_t mtvec = 0;
  std::uint32_t mepc = 0;
  std::uint32_t mcause = 0;
  std::uint32_t mtval = 0;
  std::uint32_t mscratch = 0;
  std::uint64_t utime = 0;

  void reset() {
    pc = P::kBootAddress;
    x.fill(0);
    mstatus_mie = false;
    mstatus_mpie = true;
    mie_mfie = 0;
    mie_meie = mie_mtie = mie_msie = false;
    mip_mfip = 0;
    mip_meip = mip_mtip = mip_msip = false;
    mtvec = mepc = mcause = mtval = mscratch = 0;
    utime = 0;
    mem.reset_memory();
    mem.load_image();
  }

  std::uint32_t csr_mstatus() const {
    return (0x3u << 11) | (mstatus_mpie ? (1u << 7) : 0u) |
           (mstatus_mie ? (1u << 3) : 0u);
  }
  std::uint32_t csr_mie() const {
    return (static_cast<std::uint32_t>(mie_mfie) << 16) |
           (mie_meie ? (1u << 11) : 0u) | (mie_mtie ? (1u << 7) : 0u) |
           (mie_msie ? (1u << 3) : 0u);
  }
  std::uint32_t csr_mip() const {
    return (static_cast<std::uint32_t>(mip_mfip) << 16) |
           (mip_meip ? (1u << 11) : 0u) | (mip_mtip ? (1u << 7) : 0u) |
           (mip_msip ? (1u << 3) : 0u);
  }

  RvxSnapshot snapshot() const {
    RvxSnapshot s;
    s.pc = pc;
    s.x = x;
    s.mstatus = csr_mstatus();
    s.mie = csr_mie();
    s.mtvec = mtvec;
    s.mepc = mepc;
    s.mcause = mcause;
    s.mtval = mtval;
    s.mscratch = mscratch;
    return s;
  }

  void step(const ArchInputs& in) {
    // Interrupt pending, sampled at the top of the transaction.
    mip_meip = in.irq_external;
    mip_mtip = in.irq_timer;
    mip_msip = in.irq_software;
    mip_mfip = in.irq_fast;
    utime = in.rtc;

    const std::uint32_t ins = mem.read_word(pc);
    const std::uint32_t opcode = ins & 0x7Fu;
    const std::uint32_t funct3 = (ins >> 12) & 0x7u;
    const std::uint32_t funct7 = ins >> 25;
    const std::uint32_t rd = (ins >> 7) & 0x1Fu;
    const std::uint32_t rs1 = (ins >> 15) & 0x1Fu;
    const std::uint32_t rs2 = (ins >> 20) & 0x1Fu;
    const std::uint32_t csr_addr = ins >> 20;
    const std::uint32_t a = rs1 == 0 ? 0u : x[rs1];
    const std::uint32_t b = rs2 == 0 ? 0u : x[rs2];

    const std::uint32_t imm_i = sext(ins >> 20, 12);
    const std::uint32_t imm_s =
        sext((((ins >> 25) & 0x7Fu) << 5) | ((ins >> 7) & 0x1Fu), 12);
    const std::uint32_t imm_b = sext((((ins >> 31) & 1u) << 12) |
                                         (((ins >> 7) & 1u) << 11) |
                                         (((ins >> 25) & 0x3Fu) << 5) |
                                         (((ins >> 8) & 0xFu) << 1),
                                     13);
    const std::uint32_t imm_u = ins & 0xFFFFF000u;
    const std::uint32_t imm_j = sext((((ins >> 31) & 1u) << 20) |
                                         (((ins >> 12) & 0xFFu) << 12) |
                                         (((ins >> 20) & 1u) << 11) |
                                         (((ins >> 21) & 0x3FFu) << 1),
                                     21);

    bool writes_rd = false;
    std::uint32_t rd_value = 0;
    bool do_store = false;
    bool legal_load = false;
    std::uint32_t addr = 0;
    // RTL `target_address_adder`: rs1+imm for load/store/jalr, pc+imm otherwise.
    std::uint32_t target_adder = 0;
    bool illegal = false;
    bool misaligned_load = false;
    bool misaligned_store = false;
    bool misaligned_instr = false;
    bool is_ecall = false;
    bool is_ebreak = false;
    bool is_mret = false;
    bool is_csr = false;
    std::uint32_t next_pc = pc + 4u;

    switch (opcode) {
      case 0x37u:  // lui
        writes_rd = true;
        rd_value = imm_u;
        break;
      case 0x17u:  // auipc
        writes_rd = true;
        rd_value = pc + imm_u;
        break;
      case 0x6Fu: {  // jal
        writes_rd = true;
        rd_value = pc + 4u;
        target_adder = pc + imm_j;
        if (target_adder & 0x2u) {
          misaligned_instr = true;
        } else {
          next_pc = target_adder;
        }
        break;
      }
      case 0x67u: {  // jalr
        writes_rd = true;
        rd_value = pc + 4u;
        if (funct3 != 0) {
          illegal = true;  // RTL: illegal_jalr, but rd is still written
          break;
        }
        target_adder = a + imm_i;
        if (target_adder & 0x2u) {
          misaligned_instr = true;
        } else {
          next_pc = target_adder;
        }
        break;
      }
      case 0x63u: {  // branch
        if (funct3 == 2 || funct3 == 3) {
          illegal = true;
          break;
        }
        const bool equal = a == b;
        const bool less_u = a < b;
        const bool less = ((a ^ b) & 0x80000000u) ? ((a >> 31) != 0) : less_u;
        bool taken = false;
        switch (funct3) {
          case 0: taken = equal; break;
          case 1: taken = !equal; break;
          case 4: taken = less; break;
          case 5: taken = !less; break;
          case 6: taken = less_u; break;
          default: taken = !less_u; break;
        }
        target_adder = pc + imm_b;
        if (taken) {
          if (target_adder & 0x2u) {
            misaligned_instr = true;
          } else {
            next_pc = target_adder;
          }
        }
        break;
      }
      case 0x03u: {  // load
        if (funct3 == 3 || funct3 == 6 || funct3 == 7) {
          illegal = true;
          // RTL: load = load_type & ~illegal_load is 0, so load_pending is 0
          // and the writeback of `read_data` still retires.  For a single-cycle
          // fetch the bus read data is the instruction word itself.
          writes_rd = true;
          rd_value = ins;
          break;
        }
        addr = a + imm_i;
        target_adder = addr;
        const bool word = (funct3 & 0x3u) == 0x2u;
        const bool half = (funct3 & 0x3u) == 0x1u;
        if ((word && ((addr >> 1) & 1u || (addr & 1u))) ||
            (half && (addr & 1u))) {
          misaligned_load = true;
          break;
        }
        legal_load = true;
        writes_rd = true;
        const std::uint32_t word_data = mem.read_word(addr & 0xFFFFFFFCu);
        const std::uint32_t shift = 8u * (addr & 0x3u);
        const std::uint32_t byte_data = (word_data >> shift) & 0xFFu;
        const std::uint32_t half_data =
            ((addr >> 1) & 1u) ? ((word_data >> 16) & 0xFFFFu)
                               : (word_data & 0xFFFFu);
        const bool load_unsigned = (funct3 & 0x4u) != 0;
        switch (funct3 & 0x3u) {
          case 0:
            rd_value = load_unsigned
                           ? byte_data
                           : (((byte_data & 0x80u) ? 0xFFFFFF00u : 0u) | byte_data);
            break;
          case 1:
            rd_value = load_unsigned
                           ? half_data
                           : (((half_data & 0x8000u) ? 0xFFFF0000u : 0u) | half_data);
            break;
          default:
            rd_value = word_data;
            break;
        }
        break;
      }
      case 0x23u: {  // store
        if ((funct3 & 0x4u) != 0 || (funct3 & 0x3u) == 0x3u) {
          illegal = true;
          break;
        }
        addr = a + imm_s;
        target_adder = addr;
        const bool word = (funct3 & 0x3u) == 0x2u;
        const bool half = (funct3 & 0x3u) == 0x1u;
        if ((word && ((addr >> 1) & 1u || (addr & 1u))) ||
            (half && (addr & 1u))) {
          misaligned_store = true;
          break;
        }
        do_store = true;
        break;
      }
      case 0x13u: {  // op-imm
        writes_rd = true;
        switch (funct3) {
          case 0: rd_value = a + imm_i; break;
          case 2:
            rd_value = (((a ^ imm_i) & 0x80000000u) ? ((a >> 31) != 0)
                                                    : (a < imm_i))
                           ? 1u
                           : 0u;
            break;
          case 3: rd_value = (a < imm_i) ? 1u : 0u; break;
          case 4: rd_value = a ^ imm_i; break;
          case 6: rd_value = a | imm_i; break;
          case 7: rd_value = a & imm_i; break;
          case 1:
            if (funct7 != 0) {
              illegal = true;
              rd_value = a << (imm_i & 0x1Fu);
            } else {
              rd_value = a << (imm_i & 0x1Fu);
            }
            break;
          case 5:
            if (funct7 == 0) {
              rd_value = a >> (imm_i & 0x1Fu);
            } else if (funct7 == 0x20) {
              rd_value = static_cast<std::uint32_t>(
                  static_cast<std::int32_t>(a) >> (imm_i & 0x1Fu));
            } else {
              illegal = true;
              rd_value = a >> (imm_i & 0x1Fu);
            }
            break;
          default: break;
        }
        break;
      }
      case 0x33u: {  // op
        writes_rd = true;
        switch (funct3) {
          case 0:
            if (funct7 == 0) {
              rd_value = a + b;
            } else if (funct7 == 0x20) {
              rd_value = a - b;
            } else {
              illegal = true;
              rd_value = a + b;
            }
            break;
          case 1:
            if (funct7 != 0) {
              illegal = true;
            }
            rd_value = a << (b & 0x1Fu);
            break;
          case 2:
            if (funct7 != 0) {
              illegal = true;
            }
            rd_value = (((a ^ b) & 0x80000000u) ? ((a >> 31) != 0) : (a < b))
                           ? 1u
                           : 0u;
            break;
          case 3:
            if (funct7 != 0) {
              illegal = true;
            }
            rd_value = (a < b) ? 1u : 0u;
            break;
          case 4:
            if (funct7 != 0) {
              illegal = true;
            }
            rd_value = a ^ b;
            break;
          case 5:
            if (funct7 == 0) {
              rd_value = a >> (b & 0x1Fu);
            } else if (funct7 == 0x20) {
              rd_value = static_cast<std::uint32_t>(
                  static_cast<std::int32_t>(a) >> (b & 0x1Fu));
            } else {
              illegal = true;
              rd_value = a >> (b & 0x1Fu);
            }
            break;
          case 6:
            if (funct7 != 0) {
              illegal = true;
            }
            rd_value = a | b;
            break;
          default:
            if (funct7 != 0) {
              illegal = true;
            }
            rd_value = a & b;
            break;
        }
        break;
      }
      case 0x0Fu:  // fence / fence.i: decoded, retires as a nop
        break;
      case 0x73u: {  // system
        is_csr = funct3 != 0 && funct3 != 4;
        if (is_csr) {
          const std::uint32_t mask = (funct3 & 0x4u) ? rs1 : a;
          std::uint32_t new_value = 0;
          switch (funct3 & 0x3u) {
            case 1: new_value = mask; break;
            case 2: new_value = csr_read(csr_addr) | mask; break;
            case 3: new_value = csr_read(csr_addr) & ~mask; break;
            default: new_value = csr_read(csr_addr); break;
          }
          writes_rd = true;
          rd_value = csr_read(csr_addr);
          pending_csr_addr = csr_addr;
          pending_csr_value = new_value;
          pending_csr_write = true;
        } else if (funct3 == 0 && funct7 == 0 && rs1 == 0 && rs2 == 0 && rd == 0) {
          is_ecall = true;
        } else if (funct3 == 0 && funct7 == 0 && rs1 == 0 && rs2 == 1 && rd == 0) {
          is_ebreak = true;
        } else if (funct3 == 0 && funct7 == 0x18 && rs1 == 0 && rs2 == 2 &&
                   rd == 0) {
          is_mret = true;
        } else {
          illegal = true;
        }
        break;
      }
      default:
        illegal = true;
        break;
    }

    // ---- trap decision -----------------------------------------------------
    const bool exception_pending = illegal || misaligned_load ||
                                   misaligned_store || misaligned_instr;
    const bool interrupt_pending =
        (mie_meie && mip_meip) || (mie_mtie && mip_mtip) ||
        (mie_msie && mip_msip) || ((mie_mfie & mip_mfip) != 0);
    const bool take_trap = (mstatus_mie && interrupt_pending) ||
                           exception_pending || is_ecall || is_ebreak;

    if (take_trap) {
      // A trapping load or store issues no bus request.
      do_store = false;
      if (legal_load) {
        writes_rd = false;  // load_pending blocks the writeback
      }
      // RTL quirk: `take_trap` is a level, and mstatus.mie is only cleared on
      // the *next* edge (the one that enters STATE_TRAP_TAKEN).  So while that
      // cycle runs the hart still reports the interrupt as pending and writes
      // mepc a second time, with the PC it has advanced to.  An interrupt
      // therefore returns to trapping_pc + 4, not to the interrupted
      // instruction.  Exceptions are unaffected: their instruction has been
      // flushed by then, so take_trap is low again.
      const bool irq_still_pending = mstatus_mie && interrupt_pending;
      const bool pc_advanced = !(legal_load || do_store);
      const std::uint32_t mepc_after_advance = pc_advanced ? next_pc : pc;
      std::uint32_t cause = 0;
      bool interrupt_flag = false;
      if (illegal) {
        cause = 2;
      } else if (misaligned_instr) {
        cause = 0;
      } else if (is_ecall) {
        cause = 11;
      } else if (is_ebreak) {
        cause = 3;
      } else if (misaligned_store) {
        cause = 6;
      } else if (misaligned_load) {
        cause = 4;
      } else {
        bool found = false;
        for (int i = 0; i < 16 && !found; ++i) {
          if (mstatus_mie && ((mie_mfie >> i) & 1u) && ((mip_mfip >> i) & 1u)) {
            cause = static_cast<std::uint32_t>(i + 16);
            interrupt_flag = true;
            found = true;
          }
        }
        if (!found && mstatus_mie && mie_meie && mip_meip) {
          cause = 11;
          interrupt_flag = true;
        } else if (!found && mstatus_mie && mie_msie && mip_msip) {
          cause = 3;
          interrupt_flag = true;
        } else if (!found && mstatus_mie && mie_mtie && mip_mtip) {
          cause = 7;
          interrupt_flag = true;
        }
      }
      mepc = irq_still_pending ? mepc_after_advance : pc;
      mcause = (interrupt_flag ? 0x80000000u : 0u) | (cause & 0x1Fu);
      const bool address_exception =
          misaligned_load || misaligned_store || misaligned_instr;
      mtval = address_exception ? target_adder : (is_ebreak ? pc : 0u);
      mstatus_mpie = mstatus_mie;
      mstatus_mie = false;
      const std::uint32_t offset = (cause & 0x1Fu) << 2;
      next_pc = ((mtvec & 0x3u) == 0x1u && interrupt_flag)
                    ? ((mtvec & 0xFFFFFFFCu) + offset)
                    : (mtvec & 0xFFFFFFFCu);
      // mstatus / mepc / mcause / mtval writes from the trapping instruction
      // lose to the trap entry; every other CSR write still lands.
      pending_csr_write = false;
    } else if (is_mret) {
      next_pc = mepc;
      mstatus_mie = mstatus_mpie;
      mstatus_mpie = true;
    }

    // ---- commit ------------------------------------------------------------
    if (do_store) {
      write_memory(addr, b, funct3);
    }
    if (pending_csr_write) {
      csr_write(pending_csr_addr, pending_csr_value);
    }
    if (writes_rd && rd != 0) {
      x[rd] = rd_value;
    }
    pc = next_pc;
  }

 private:
  bool pending_csr_write = false;
  std::uint32_t pending_csr_addr = 0;
  std::uint32_t pending_csr_value = 0;

  void write_memory(std::uint32_t addr, std::uint32_t value,
                    std::uint32_t funct3) {
    if (addr >= P::kMemoryBytes) {
      return;
    }
    std::uint32_t& word = mem.ram[addr >> 2];
    const std::uint32_t shift = 8u * (addr & 0x3u);
    switch (funct3 & 0x3u) {
      case 0: {
        const std::uint32_t mask = 0xFFu << shift;
        word = (word & ~mask) | ((value & 0xFFu) << shift);
        break;
      }
      case 1: {
        const std::uint32_t mask = 0xFFFFu << shift;
        word = (word & ~mask) | ((value & 0xFFFFu) << shift);
        break;
      }
      default:
        word = value;
        break;
    }
  }

  std::uint32_t csr_read(std::uint32_t addr) const {
    switch (addr) {
      case 0xF12u: return 0x00000018u;
      case 0xF13u: return 0x00000006u;
      case 0xC00u: case 0xB00u: return 0;  // cycle counters are not modelled
      case 0xC80u: case 0xB80u: return 0;
      case 0xC01u: return static_cast<std::uint32_t>(utime);
      case 0xC81u: return static_cast<std::uint32_t>(utime >> 32);
      case 0xC02u: case 0xB02u: return 0;  // instret counters are not modelled
      case 0xC82u: case 0xB82u: return 0;
      case 0x300u: return csr_mstatus();
      case 0x310u: return 0;
      case 0x301u: return 0x40000100u;
      case 0x304u: return csr_mie();
      case 0x305u: return mtvec;
      case 0x340u: return mscratch;
      case 0x341u: return mepc;
      case 0x342u: return mcause;
      case 0x343u: return mtval;
      case 0x344u: return csr_mip();
      default: return 0;
    }
  }

  void csr_write(std::uint32_t addr, std::uint32_t value) {
    switch (addr) {
      case 0x300u:
        mstatus_mie = ((value >> 3) & 1u) != 0;
        mstatus_mpie = ((value >> 7) & 1u) != 0;
        break;
      case 0x304u:
        mie_mfie = static_cast<std::uint16_t>(value >> 16);
        mie_meie = ((value >> 11) & 1u) != 0;
        mie_mtie = ((value >> 7) & 1u) != 0;
        mie_msie = ((value >> 3) & 1u) != 0;
        break;
      case 0x305u:
        mtvec = (value & 0xFFFFFFFCu) | (value & 0x1u);
        break;
      case 0x340u: mscratch = value; break;
      case 0x341u: mepc = value & 0xFFFFFFFCu; break;
      case 0x342u: mcause = value; break;
      case 0x343u: mtval = value; break;
      default: break;  // read-only and unimplemented CSRs
    }
  }
};

}  // namespace rvx_core
}  // namespace cbb_sc
