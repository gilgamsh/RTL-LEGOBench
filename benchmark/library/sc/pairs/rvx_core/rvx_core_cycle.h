// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_P companion for frozen library module `rvx_core`.
//
// RTL:      benchmark/library/rtl/rvx_core.sv
// Contract: benchmark/library/contracts/rvx_0004.json
//
// Cycle-accurate companion.  Every register and every combinational assign of
// the RTL is transcribed one for one; nothing is "cleaned up".  Three RTL
// properties are modelled literally because they are observable on the bus or
// in the architectural state:
//
//   * the hart is a single-cycle fetch/decode/execute machine whose *address*
//     bus carries `next_program_counter`, not the current PC.  The frozen
//     rvx_ram registers read_data, so the instruction for PC N arrives exactly
//     when the PC register becomes N.  Against a combinational memory the RTL
//     has a genuine combinational loop (instruction -> take_branch ->
//     next_address -> instruction_address -> read_data -> instruction) and
//     iverilog spins forever; the one-cycle memory is not an optimisation, it
//     is what makes the RTL simulate at all;
//
//   * a taken trap spends one extra cycle on the bus: the PC first advances to
//     pc+4 (`program_counter_source` is still PC_NEXT while current_state is
//     OPERATING) and only then to `trap_address`;
//
//   * an instruction that traps still writes its rd when the write is not
//     blocked by load_pending.  `flush` is `current_state != STATE_OPERATING`,
//     which is false on the trapping cycle, so e.g. a `jal` to a misaligned
//     target and an illegal OP both retire their destination register while
//     also taking the exception.  See pair.json -> contract_deviations.
//
// The hart is modelled together with the frozen `rvx_ram` slave it is specified
// against.  That is not a convenience: rvx_ram registers read_data and the
// responses, so what the hart sees at a posedge is what the slave latched at
// the *previous* posedge, and the slave's latch uses the bus value the hart
// presents at that posedge -- which the testbench, driving at negedges, has
// already changed.  Putting the slave outside the clocked process makes those
// two views disagree (they do, for one cycle, on every reset release).  So the
// slave lives here, and its registered outputs are recomputed between the two
// `compute_comb()` passes exactly as the RTL's non-blocking assignments do.
//
// Register-transfer convention: one SC_METHOD per posedge with three phases,
// plain member variables as the registers.  `compute_comb()` runs twice, before
// and after `update_regs()`, because every output of this module is a
// combinational function of the *current* registers -- the bus signals must
// show the post-edge values that the co-simulation samples.
#pragma once

#include <systemc>

#include <array>
#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rvx_core_params.h"

namespace cbb_sc {
namespace rvx_core {

template <typename P = Params>
class RvxCoreCycle : public sc_core::sc_module {
 public:
  // Global signals
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> halt{"halt"};

  // IO interface
  sc_core::sc_out<std::uint32_t> rw_address{"rw_address"};
  sc_core::sc_out<std::uint32_t> read_data{"read_data"};
  sc_core::sc_out<bool> read_request{"read_request"};
  sc_core::sc_out<bool> read_response{"read_response"};
  sc_core::sc_out<std::uint32_t> write_data{"write_data"};
  sc_core::sc_out<std::uint8_t> write_strobe{"write_strobe"};
  sc_core::sc_out<bool> write_request{"write_request"};
  sc_core::sc_out<bool> write_response{"write_response"};

  // Interrupts
  sc_core::sc_in<bool> irq_external{"irq_external"};
  sc_core::sc_out<bool> irq_external_response{"irq_external_response"};
  sc_core::sc_in<bool> irq_timer{"irq_timer"};
  sc_core::sc_out<bool> irq_timer_response{"irq_timer_response"};
  sc_core::sc_in<bool> irq_software{"irq_software"};
  sc_core::sc_out<bool> irq_software_response{"irq_software_response"};
  sc_core::sc_in<std::uint16_t> irq_fast{"irq_fast"};
  sc_core::sc_out<std::uint16_t> irq_fast_response{"irq_fast_response"};

  sc_core::sc_in<std::uint64_t> real_time_clock{"real_time_clock"};

  SC_HAS_PROCESS(RvxCoreCycle);
  explicit RvxCoreCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    // Synchronous active-high reset: no asynchronous edge in the sensitivity.
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

  // The standard bus slave (frozen rvx_ram) the hart is specified against.
  RvxMemory bus{};

  // ---- observation points used by the testbench snapshot -------------------
  std::uint32_t pc() const { return program_counter_; }
  std::uint32_t x(int i) const { return integer_file_[static_cast<std::size_t>(i)]; }
  std::uint32_t mstatus() const { return csr_mstatus_value(); }
  std::uint32_t mie() const { return csr_mie_value(); }
  std::uint32_t mtvec() const { return csr_mtvec_; }
  std::uint32_t mepc() const { return csr_mepc_; }
  std::uint32_t mcause() const { return csr_mcause_; }
  std::uint32_t mtval() const { return csr_mtval_; }
  std::uint32_t mscratch() const { return csr_mscratch_; }
  std::uint32_t state() const { return current_state_; }

 private:
  // ------------------------------------------------------------------ constants
  static constexpr std::uint32_t kNop = 0x00000013u;
  static constexpr std::uint32_t kBoot = P::kBootAddress;

  static constexpr std::uint32_t MARCHID = 0xF12u;
  static constexpr std::uint32_t MIMPID = 0xF13u;
  static constexpr std::uint32_t CYCLE = 0xC00u;
  static constexpr std::uint32_t TIME = 0xC01u;
  static constexpr std::uint32_t INSTRET = 0xC02u;
  static constexpr std::uint32_t CYCLEH = 0xC80u;
  static constexpr std::uint32_t TIMEH = 0xC81u;
  static constexpr std::uint32_t INSTRETH = 0xC82u;
  static constexpr std::uint32_t MSTATUS = 0x300u;
  static constexpr std::uint32_t MSTATUSH = 0x310u;
  static constexpr std::uint32_t MISA = 0x301u;
  static constexpr std::uint32_t MIE = 0x304u;
  static constexpr std::uint32_t MTVEC = 0x305u;
  static constexpr std::uint32_t MSCRATCH = 0x340u;
  static constexpr std::uint32_t MEPC = 0x341u;
  static constexpr std::uint32_t MCAUSE = 0x342u;
  static constexpr std::uint32_t MTVAL = 0x343u;
  static constexpr std::uint32_t MIP = 0x344u;
  static constexpr std::uint32_t MCYCLE = 0xB00u;
  static constexpr std::uint32_t MINSTRET = 0xB02u;
  static constexpr std::uint32_t MCYCLEH = 0xB80u;
  static constexpr std::uint32_t MINSTRETH = 0xB82u;

  static constexpr std::uint32_t WB_ALU = 0u;
  static constexpr std::uint32_t WB_LOAD_UNIT = 1u;
  static constexpr std::uint32_t WB_UPPER_IMM = 2u;
  static constexpr std::uint32_t WB_TARGET_ADDER = 3u;
  static constexpr std::uint32_t WB_CSR = 4u;
  static constexpr std::uint32_t WB_PC_PLUS_4 = 5u;

  static constexpr std::uint32_t I_TYPE = 1u;
  static constexpr std::uint32_t S_TYPE = 2u;
  static constexpr std::uint32_t B_TYPE = 3u;
  static constexpr std::uint32_t U_TYPE = 4u;
  static constexpr std::uint32_t J_TYPE = 5u;
  static constexpr std::uint32_t CSR_TYPE = 6u;

  static constexpr std::uint32_t PC_BOOT = 0u;
  static constexpr std::uint32_t PC_EPC = 1u;
  static constexpr std::uint32_t PC_TRAP = 2u;
  static constexpr std::uint32_t PC_NEXT = 3u;

  static constexpr std::uint32_t STATE_RESET = 0x1u;
  static constexpr std::uint32_t STATE_OPERATING = 0x2u;
  static constexpr std::uint32_t STATE_TRAP_TAKEN = 0x4u;
  static constexpr std::uint32_t STATE_TRAP_RETURN = 0x8u;

  static constexpr std::uint32_t OPCODE_OP = 0x33u;
  static constexpr std::uint32_t OPCODE_OP_IMM = 0x13u;
  static constexpr std::uint32_t OPCODE_LOAD = 0x03u;
  static constexpr std::uint32_t OPCODE_STORE = 0x23u;
  static constexpr std::uint32_t OPCODE_BRANCH = 0x63u;
  static constexpr std::uint32_t OPCODE_JAL = 0x6Fu;
  static constexpr std::uint32_t OPCODE_JALR = 0x67u;
  static constexpr std::uint32_t OPCODE_LUI = 0x37u;
  static constexpr std::uint32_t OPCODE_AUIPC = 0x17u;
  static constexpr std::uint32_t OPCODE_MISC_MEM = 0x0Fu;
  static constexpr std::uint32_t OPCODE_SYSTEM = 0x73u;

  // ------------------------------------------------------------------ registers
  bool reset_reg_ = true;

  std::uint32_t prev_instruction_address_ = kBoot;
  bool prev_load_request_ = false;
  std::uint32_t prev_rw_address_ = 0;
  bool prev_read_request_ = false;
  std::uint32_t prev_write_data_ = 0;
  bool prev_write_request_ = false;
  std::uint8_t prev_write_strobe_ = 0;

  std::uint32_t prev_instruction_ = kNop;
  std::uint32_t program_counter_ = kBoot;
  std::array<std::uint32_t, 32> integer_file_{};
  std::uint32_t current_state_ = STATE_RESET;

  bool csr_mstatus_mie_ = false;
  bool csr_mstatus_mpie_ = true;
  std::uint16_t csr_mie_mfie_ = 0;
  bool csr_mie_meie_ = false;
  bool csr_mie_mtie_ = false;
  bool csr_mie_msie_ = false;
  std::uint16_t csr_mip_mfip_ = 0;
  bool csr_mip_meip_ = false;
  bool csr_mip_mtip_ = false;
  bool csr_mip_msip_ = false;
  std::uint32_t csr_mepc_ = 0;
  std::uint32_t csr_mscratch_ = 0;
  std::uint64_t csr_mcycle_ = 0;
  std::uint64_t csr_minstret_ = 0;
  std::uint64_t csr_utime_ = 0;
  std::uint32_t csr_mcause_ = 0;
  std::uint32_t csr_mcause_code_ = 0;
  bool csr_mcause_interrupt_flag_ = false;
  std::uint32_t csr_mtval_ = 0;
  std::uint32_t csr_mtvec_ = 0;

  // The three bus inputs come from a *registered* slave (rvx_ram latches
  // read_data, read_response and write_response at the posedge), so they behave
  // like registers, not like ordinary combinational inputs.  The testbench
  // keeps the pair's "drive at the negedge" convention, which means the value
  // presented at a posedge is the one the slave will hold *during the cycle
  // that starts there*.  M_P therefore latches them: the pre-edge network (the
  // one whose results the registers capture) uses the values from the previous
  // edge, exactly as the RTL's `instruction` mux does, and the post-edge
  // network uses the freshly presented ones.
  struct BusIn {
    std::uint32_t read_data = 0;
    bool read_response = false;
    bool write_response = false;
  };

  // ------------------------------------------------- combinational network
  struct Comb {
    bool reset_internal = false;
    bool clock_enable = false;
    bool flush = false;
    std::uint32_t instruction = kNop;
    std::uint32_t instruction_address = kBoot;
    std::uint32_t next_program_counter = kBoot;
    std::uint32_t program_counter_source = PC_BOOT;
    std::uint32_t next_state = STATE_RESET;
    std::uint32_t next_address = 0;
    std::uint32_t target_address_adder = 0;
    std::uint32_t branch_target_address = 0;
    bool take_branch = false;
    bool take_trap = false;
    bool mret = false;
    std::uint32_t immediate = 0;
    std::uint32_t rs1_data = 0;
    std::uint32_t rs2_data = 0;
    std::uint32_t alu_output = 0;
    std::uint32_t writeback = 0;
    std::uint32_t load_data = 0;
    std::uint32_t csr_data_out = 0;
    std::uint32_t csr_write_data = 0;
    bool load = false;
    bool store = false;
    bool load_request = false;
    bool store_request = false;
    bool load_pending = false;
    bool store_pending = false;
    bool load_commit_cycle = false;
    bool store_commit_cycle = false;
    std::uint32_t rw_address_internal = 0;
    std::uint32_t write_data_internal = 0;
    std::uint8_t write_strobe_internal = 0;
    bool integer_file_write_enable = false;
    bool csr_file_write_enable = false;
    bool misaligned_load = false;
    bool misaligned_store = false;
    bool misaligned_instruction_address = false;
    bool illegal_instruction = false;
    bool ecall = false;
    bool ebreak = false;
    bool interrupt_pending = false;
    bool exception_pending = false;
    std::uint32_t trap_address = 0;
    std::uint32_t csr_mstatus = 0;
    std::uint32_t csr_mie = 0;
    std::uint32_t csr_mip = 0;
    bool irq_external_response = false;
    bool irq_timer_response = false;
    bool irq_software_response = false;
    std::uint16_t irq_fast_response = 0;
    // bus outputs
    std::uint32_t o_rw_address = 0;
    bool o_read_request = false;
    std::uint32_t o_write_data = 0;
    std::uint8_t o_write_strobe = 0;
    bool o_write_request = false;
  };
  Comb c_{};

  std::uint32_t csr_mstatus_value() const {
    return (0x3u << 11) | (csr_mstatus_mpie_ ? (1u << 7) : 0u) |
           (csr_mstatus_mie_ ? (1u << 3) : 0u);
  }
  std::uint32_t csr_mie_value() const {
    return (static_cast<std::uint32_t>(csr_mie_mfie_) << 16) |
           (csr_mie_meie_ ? (1u << 11) : 0u) |
           (csr_mie_mtie_ ? (1u << 7) : 0u) |
           (csr_mie_msie_ ? (1u << 3) : 0u);
  }
  std::uint32_t csr_mip_value() const {
    return (static_cast<std::uint32_t>(csr_mip_mfip_) << 16) |
           (csr_mip_meip_ ? (1u << 11) : 0u) |
           (csr_mip_mtip_ ? (1u << 7) : 0u) |
           (csr_mip_msip_ ? (1u << 3) : 0u);
  }

  void compute_comb(const BusIn& bus) {
    Comb& n = c_;
    n.reset_internal = reset.read() | reset_reg_;

    n.clock_enable = !(halt.read() | (prev_read_request_ & !bus.read_response) |
                       (prev_write_request_ & !bus.write_response));

    n.load_commit_cycle = prev_load_request_ & bus.read_response;
    n.store_commit_cycle = prev_write_request_ & bus.write_response;
    n.flush = current_state_ != STATE_OPERATING;

    n.instruction =
        n.flush ? kNop
                : ((!n.clock_enable | n.load_commit_cycle | n.store_commit_cycle)
                       ? prev_instruction_
                       : bus.read_data);

    const std::uint32_t ins = n.instruction;
    const std::uint32_t opcode = ins & 0x7Fu;
    const std::uint32_t funct3 = (ins >> 12) & 0x7u;
    const std::uint32_t funct7 = ins >> 25;
    const std::uint32_t rs1_addr = (ins >> 15) & 0x1Fu;
    const std::uint32_t rs2_addr = (ins >> 20) & 0x1Fu;
    const std::uint32_t rd_addr = (ins >> 7) & 0x1Fu;
    const std::uint32_t csr_addr = ins >> 20;

    const bool branch_type = opcode == OPCODE_BRANCH;
    const bool jal_type = opcode == OPCODE_JAL;
    const bool jalr_type = opcode == OPCODE_JALR;
    const bool auipc_type = opcode == OPCODE_AUIPC;
    const bool lui_type = opcode == OPCODE_LUI;
    const bool load_type = opcode == OPCODE_LOAD;
    const bool store_type = opcode == OPCODE_STORE;
    const bool system_type = opcode == OPCODE_SYSTEM;
    const bool op_type = opcode == OPCODE_OP;
    const bool op_imm_type = opcode == OPCODE_OP_IMM;
    const bool misc_mem_type = opcode == OPCODE_MISC_MEM;

    const bool addi = op_imm_type && funct3 == 0;
    const bool slti = op_imm_type && funct3 == 2;
    const bool sltiu = op_imm_type && funct3 == 3;
    const bool andi = op_imm_type && funct3 == 7;
    const bool ori = op_imm_type && funct3 == 6;
    const bool xori = op_imm_type && funct3 == 4;
    const bool slli = op_imm_type && funct3 == 1 && funct7 == 0;
    const bool srli = op_imm_type && funct3 == 5 && funct7 == 0;
    const bool srai = op_imm_type && funct3 == 5 && funct7 == 0x20;
    const bool add = op_type && funct3 == 0 && funct7 == 0;
    const bool sub = op_type && funct3 == 0 && funct7 == 0x20;
    const bool slt = op_type && funct3 == 2 && funct7 == 0;
    const bool sltu = op_type && funct3 == 3 && funct7 == 0;
    const bool is_and = op_type && funct3 == 7 && funct7 == 0;
    const bool is_or = op_type && funct3 == 6 && funct7 == 0;
    const bool is_xor = op_type && funct3 == 4 && funct7 == 0;
    const bool sll = op_type && funct3 == 1 && funct7 == 0;
    const bool srl = op_type && funct3 == 5 && funct7 == 0;
    const bool sra = op_type && funct3 == 5 && funct7 == 0x20;

    const bool csrxxx = system_type && funct3 != 0 && funct3 != 4;
    n.ecall = system_type && funct3 == 0 && funct7 == 0 && rs1_addr == 0 &&
              rs2_addr == 0 && rd_addr == 0;
    n.ebreak = system_type && funct3 == 0 && funct7 == 0 && rs1_addr == 0 &&
               rs2_addr == 1 && rd_addr == 0;
    n.mret = system_type && funct3 == 0 && funct7 == 0x18 && rs1_addr == 0 &&
             rs2_addr == 2 && rd_addr == 0;

    const bool illegal_store =
        store_type && ((funct3 & 0x4u) != 0 || (funct3 & 0x3u) == 0x3u);
    const bool illegal_load =
        load_type && (funct3 == 3 || funct3 == 6 || funct3 == 7);
    const bool illegal_jalr = jalr_type && funct3 != 0;
    const bool illegal_branch = branch_type && (funct3 == 2 || funct3 == 3);
    const bool illegal_op =
        op_type && !(add | sub | slt | sltu | is_and | is_or | is_xor | sll |
                     srl | sra);
    const bool illegal_op_imm =
        op_imm_type && !(addi | slti | sltiu | andi | ori | xori | slli | srli |
                         srai);
    const bool illegal_system =
        system_type && !(csrxxx || n.ecall || n.ebreak || n.mret);
    const bool unknown_type =
        !(branch_type | jal_type | jalr_type | auipc_type | lui_type |
          load_type | store_type | system_type | op_type | op_imm_type |
          misc_mem_type);
    n.illegal_instruction =
        unknown_type | illegal_store | illegal_load | illegal_jalr |
        illegal_branch | illegal_op | illegal_op_imm | illegal_system;

    n.load = load_type && !illegal_load;
    n.store = store_type && !illegal_store;

    n.rs1_data = rs1_addr == 0 ? 0u : integer_file_[rs1_addr];
    n.rs2_data = rs2_addr == 0 ? 0u : integer_file_[rs2_addr];

    // immediate generation
    std::uint32_t immediate_type = I_TYPE;
    if (op_imm_type || load_type || jalr_type) {
      immediate_type = I_TYPE;
    } else if (store_type) {
      immediate_type = S_TYPE;
    } else if (branch_type) {
      immediate_type = B_TYPE;
    } else if (jal_type) {
      immediate_type = J_TYPE;
    } else if (lui_type || auipc_type) {
      immediate_type = U_TYPE;
    } else if (csrxxx) {
      immediate_type = CSR_TYPE;
    }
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
    const std::uint32_t imm_csr = (ins >> 15) & 0x1Fu;
    switch (immediate_type) {
      case I_TYPE: n.immediate = imm_i; break;
      case S_TYPE: n.immediate = imm_s; break;
      case B_TYPE: n.immediate = imm_b; break;
      case U_TYPE: n.immediate = imm_u; break;
      case J_TYPE: n.immediate = imm_j; break;
      case CSR_TYPE: n.immediate = imm_csr; break;
      default: n.immediate = imm_i; break;
    }

    const bool is_branch = branch_type && !illegal_branch;
    const bool is_jump = jal_type || (jalr_type && !illegal_jalr);
    const bool is_equal = n.rs1_data == n.rs2_data;
    const bool is_less_than_unsigned = n.rs1_data < n.rs2_data;
    const bool is_less_than =
        ((n.rs1_data ^ n.rs2_data) & 0x80000000u) ? (n.rs1_data >> 31) != 0
                                                 : is_less_than_unsigned;
    bool branch_condition_satisfied = false;
    switch (funct3) {
      case 0: branch_condition_satisfied = is_equal; break;
      case 1: branch_condition_satisfied = !is_equal; break;
      case 4: branch_condition_satisfied = is_less_than; break;
      case 5: branch_condition_satisfied = !is_less_than; break;
      case 6: branch_condition_satisfied = is_less_than_unsigned; break;
      case 7: branch_condition_satisfied = !is_less_than_unsigned; break;
      default: branch_condition_satisfied = false; break;
    }
    n.take_branch = is_jump ? true
                            : (is_branch ? branch_condition_satisfied : false);

    const bool target_address_source = load_type || store_type || jalr_type;
    n.target_address_adder =
        target_address_source ? (n.rs1_data + n.immediate)
                              : (program_counter_ + n.immediate);
    n.branch_target_address = n.target_address_adder & 0xFFFFFFFEu;
    n.next_address =
        n.take_branch ? n.branch_target_address : program_counter_ + 4u;

    n.misaligned_instruction_address = n.take_branch && ((n.next_address >> 1) & 1u);

    const bool misaligned_word =
        (funct3 & 0x3u) == 0x2u && ((n.target_address_adder >> 1) & 1u ||
                                    (n.target_address_adder & 1u));
    const bool misaligned_half = (funct3 & 0x3u) == 0x1u &&
                                 (n.target_address_adder & 1u);
    const bool misaligned = misaligned_word || misaligned_half;
    n.misaligned_store = n.store && misaligned;
    n.misaligned_load = n.load && misaligned;

    // control signals
    const std::uint32_t alu_op =
        (funct3) | ((funct7 & 0x20u) && !(addi | slti | sltiu | andi | ori | xori)
                        ? 0x8u
                        : 0u);
    const bool alu_2nd_operand_source = (opcode >> 5) & 1u;
    const std::uint32_t alu_2nd_operand =
        alu_2nd_operand_source ? n.rs2_data : n.immediate;
    const std::uint32_t alu_adder_operand =
        (alu_op & 0x8u) ? (0u - alu_2nd_operand) : alu_2nd_operand;
    const std::uint32_t alu_srl = n.rs1_data >> (alu_2nd_operand & 0x1Fu);
    const std::uint32_t alu_sra = static_cast<std::uint32_t>(
        static_cast<std::int32_t>(n.rs1_data) >> (alu_2nd_operand & 0x1Fu));
    const std::uint32_t alu_shift_right = (alu_op & 0x8u) ? alu_sra : alu_srl;
    const bool alu_sltu = n.rs1_data < alu_2nd_operand;
    const bool alu_slt =
        ((n.rs1_data ^ alu_2nd_operand) & 0x80000000u) ? (n.rs1_data >> 31) != 0
                                                       : alu_sltu;
    switch (alu_op & 0x7u) {
      case 0: n.alu_output = n.rs1_data + alu_adder_operand; break;
      case 5: n.alu_output = alu_shift_right; break;
      case 6: n.alu_output = n.rs1_data | alu_2nd_operand; break;
      case 7: n.alu_output = n.rs1_data & alu_2nd_operand; break;
      case 4: n.alu_output = n.rs1_data ^ alu_2nd_operand; break;
      case 2: n.alu_output = alu_slt ? 1u : 0u; break;
      case 3: n.alu_output = alu_sltu ? 1u : 0u; break;
      case 1: n.alu_output = n.rs1_data << (alu_2nd_operand & 0x1Fu); break;
      default: n.alu_output = n.alu_output; break;  // RTL latch: hold
    }

    // CSR file
    n.csr_mstatus = csr_mstatus_value();
    n.csr_mie = csr_mie_value();
    n.csr_mip = csr_mip_value();
    const std::uint32_t csr_operation = funct3;
    const std::uint32_t csr_data_mask =
        (csr_operation & 0x4u) ? ((ins >> 15) & 0x1Fu) : n.rs1_data;
    switch (csr_addr) {
      case MARCHID: n.csr_data_out = 0x00000018u; break;
      case MIMPID: n.csr_data_out = 0x00000006u; break;
      case CYCLE: n.csr_data_out = static_cast<std::uint32_t>(csr_mcycle_); break;
      case CYCLEH: n.csr_data_out = static_cast<std::uint32_t>(csr_mcycle_ >> 32); break;
      case TIME: n.csr_data_out = static_cast<std::uint32_t>(csr_utime_); break;
      case TIMEH: n.csr_data_out = static_cast<std::uint32_t>(csr_utime_ >> 32); break;
      case INSTRET: n.csr_data_out = static_cast<std::uint32_t>(csr_minstret_); break;
      case INSTRETH: n.csr_data_out = static_cast<std::uint32_t>(csr_minstret_ >> 32); break;
      case MSTATUS: n.csr_data_out = n.csr_mstatus; break;
      case MSTATUSH: n.csr_data_out = 0x00000000u; break;
      case MISA: n.csr_data_out = 0x40000100u; break;
      case MIE: n.csr_data_out = n.csr_mie; break;
      case MTVEC: n.csr_data_out = csr_mtvec_; break;
      case MSCRATCH: n.csr_data_out = csr_mscratch_; break;
      case MEPC: n.csr_data_out = csr_mepc_; break;
      case MCAUSE: n.csr_data_out = csr_mcause_; break;
      case MTVAL: n.csr_data_out = csr_mtval_; break;
      case MIP: n.csr_data_out = n.csr_mip; break;
      case MCYCLE: n.csr_data_out = static_cast<std::uint32_t>(csr_mcycle_); break;
      case MCYCLEH: n.csr_data_out = static_cast<std::uint32_t>(csr_mcycle_ >> 32); break;
      case MINSTRET: n.csr_data_out = static_cast<std::uint32_t>(csr_minstret_); break;
      case MINSTRETH: n.csr_data_out = static_cast<std::uint32_t>(csr_minstret_ >> 32); break;
      default: n.csr_data_out = 0x00000000u; break;
    }
    // RTL evaluates csr_data_out in a separate always block; the write-data mux
    // therefore sees the *current* csr_data_out.  Recompute it once more so the
    // ordering above cannot leak into csr_write_data.
    n.csr_write_data = 0;
    switch (csr_operation & 0x3u) {
      case 1: n.csr_write_data = csr_data_mask; break;
      case 2: n.csr_write_data = n.csr_data_out | csr_data_mask; break;
      case 3: n.csr_write_data = n.csr_data_out & ~csr_data_mask; break;
      default: n.csr_write_data = n.csr_data_out; break;
    }

    // interrupt / exception
    n.interrupt_pending = (csr_mie_meie_ && csr_mip_meip_) ||
                          (csr_mie_mtie_ && csr_mip_mtip_) ||
                          (csr_mie_msie_ && csr_mip_msip_) ||
                          ((csr_mie_mfie_ & csr_mip_mfip_) != 0);
    n.exception_pending = n.illegal_instruction || n.misaligned_load ||
                          n.misaligned_store ||
                          n.misaligned_instruction_address;
    n.take_trap = (csr_mstatus_mie_ && n.interrupt_pending) ||
                  n.exception_pending || n.ecall || n.ebreak;

    n.load_pending = n.load && !n.load_commit_cycle;
    n.store_pending = n.store && !n.store_commit_cycle;
    n.load_request = n.load && !n.misaligned_load && !n.take_trap &&
                     !n.load_commit_cycle;
    n.store_request = n.store && !n.misaligned_store && !n.take_trap &&
                      !n.store_commit_cycle;

    // fetch / PC selection
    switch (current_state_) {
      case STATE_RESET: n.program_counter_source = PC_BOOT; break;
      case STATE_OPERATING: n.program_counter_source = PC_NEXT; break;
      case STATE_TRAP_TAKEN: n.program_counter_source = PC_TRAP; break;
      case STATE_TRAP_RETURN: n.program_counter_source = PC_EPC; break;
      default: n.program_counter_source = PC_NEXT; break;
    }
    switch (n.program_counter_source) {
      case PC_BOOT: n.next_program_counter = kBoot; break;
      case PC_EPC: n.next_program_counter = csr_mepc_; break;
      case PC_TRAP: n.next_program_counter = n.trap_address; break;
      default: n.next_program_counter = n.next_address; break;
    }
    // `instruction_address` uses the *raw* reset input, not reset_internal.
    n.instruction_address =
        reset.read()
            ? kBoot
            : (n.clock_enable ? n.next_program_counter : prev_instruction_address_);

    const std::uint32_t interrupt_address_offset = (csr_mcause_code_ & 0x1Fu) << 2;
    n.trap_address =
        ((csr_mtvec_ & 0x3u) == 0x1u && csr_mcause_interrupt_flag_)
            ? ((csr_mtvec_ & 0xFFFFFFFCu) + interrupt_address_offset)
            : (csr_mtvec_ & 0xFFFFFFFCu);

    // store data / strobe
    std::uint32_t store_byte_data = 0;
    std::uint8_t write_strobe_for_byte = 0;
    switch (n.target_address_adder & 0x3u) {
      case 0:
        store_byte_data = n.rs2_data & 0xFFu;
        write_strobe_for_byte = 0x1u;
        break;
      case 1:
        store_byte_data = (n.rs2_data & 0xFFu) << 8;
        write_strobe_for_byte = 0x2u;
        break;
      case 2:
        store_byte_data = (n.rs2_data & 0xFFu) << 16;
        write_strobe_for_byte = 0x4u;
        break;
      default:
        store_byte_data = (n.rs2_data & 0xFFu) << 24;
        write_strobe_for_byte = 0x8u;
        break;
    }
    std::uint32_t store_half_data = 0;
    std::uint8_t write_strobe_for_half = 0;
    if ((n.target_address_adder >> 1) & 1u) {
      store_half_data = (n.rs2_data & 0xFFFFu) << 16;
      write_strobe_for_half = 0xCu;
    } else {
      store_half_data = n.rs2_data & 0xFFFFu;
      write_strobe_for_half = 0x3u;
    }

    n.rw_address_internal =
        (n.load_request || n.store_request)
            ? (n.target_address_adder & 0xFFFFFFFCu)
            : n.instruction_address;

    n.o_read_request = n.reset_internal
                           ? false
                           : (n.clock_enable ? !n.store_request
                                             : prev_read_request_);
    n.o_write_request = n.reset_internal
                            ? false
                            : (n.clock_enable ? n.store_request
                                              : prev_write_request_);
    n.o_rw_address = n.reset_internal
                         ? 0u
                         : (n.clock_enable ? n.rw_address_internal
                                           : prev_rw_address_);
    // write_strobe_for_byte/half are gated by the *output* write_request.
    if (n.o_write_request) {
      // recompute with the resolved request level
      switch (n.target_address_adder & 0x3u) {
        case 0: write_strobe_for_byte = 0x1u; break;
        case 1: write_strobe_for_byte = 0x2u; break;
        case 2: write_strobe_for_byte = 0x4u; break;
        default: write_strobe_for_byte = 0x8u; break;
      }
      if ((n.target_address_adder >> 1) & 1u) {
        write_strobe_for_half = 0xCu;
      } else {
        write_strobe_for_half = 0x3u;
      }
    } else {
      write_strobe_for_byte = 0;
      write_strobe_for_half = 0;
    }
    switch (funct3) {
      case 0:
        n.write_strobe_internal = write_strobe_for_byte;
        n.write_data_internal = store_byte_data;
        break;
      case 1:
        n.write_strobe_internal = write_strobe_for_half;
        n.write_data_internal = store_half_data;
        break;
      case 2:
        n.write_strobe_internal = n.o_write_request ? 0xFu : 0x0u;
        n.write_data_internal = n.rs2_data;
        break;
      default:
        n.write_strobe_internal = n.o_write_request ? 0xFu : 0x0u;
        n.write_data_internal = n.rs2_data;
        break;
    }
    n.o_write_data =
        n.reset_internal ? 0u
                         : (n.clock_enable ? n.write_data_internal
                                           : prev_write_data_);
    n.o_write_strobe =
        n.reset_internal ? 0u
                         : (n.clock_enable ? n.write_strobe_internal
                                           : prev_write_strobe_);

    // writeback
    std::uint32_t writeback_mux_selector = WB_ALU;
    if (op_type || op_imm_type) {
      writeback_mux_selector = WB_ALU;
    } else if (load_type) {
      writeback_mux_selector = WB_LOAD_UNIT;
    } else if (jal_type || jalr_type) {
      writeback_mux_selector = WB_PC_PLUS_4;
    } else if (lui_type) {
      writeback_mux_selector = WB_UPPER_IMM;
    } else if (auipc_type) {
      writeback_mux_selector = WB_TARGET_ADDER;
    } else if (csrxxx) {
      writeback_mux_selector = WB_CSR;
    }
    const std::uint32_t load_size = funct3 & 0x3u;
    const bool load_unsigned = (funct3 & 0x4u) != 0;
    std::uint32_t load_byte_data = 0;
    switch (n.target_address_adder & 0x3u) {
      case 0: load_byte_data = bus.read_data & 0xFFu; break;
      case 1: load_byte_data = (bus.read_data >> 8) & 0xFFu; break;
      case 2: load_byte_data = (bus.read_data >> 16) & 0xFFu; break;
      default: load_byte_data = (bus.read_data >> 24) & 0xFFu; break;
    }
    const std::uint32_t load_half_data =
        ((n.target_address_adder >> 1) & 1u) ? ((bus.read_data >> 16) & 0xFFFFu)
                                             : (bus.read_data & 0xFFFFu);
    const std::uint32_t load_byte_upper =
        load_unsigned ? 0u
                      : ((load_byte_data & 0x80u) ? 0xFFFFFF00u : 0u);
    const std::uint32_t load_half_upper =
        load_unsigned ? 0u
                      : ((load_half_data & 0x8000u) ? 0xFFFF0000u : 0u);
    switch (load_size) {
      case 0: n.load_data = load_byte_upper | load_byte_data; break;
      case 1: n.load_data = load_half_upper | load_half_data; break;
      default: n.load_data = bus.read_data; break;
    }
    switch (writeback_mux_selector) {
      case WB_ALU: n.writeback = n.alu_output; break;
      case WB_LOAD_UNIT: n.writeback = n.load_data; break;
      case WB_UPPER_IMM: n.writeback = n.immediate; break;
      case WB_TARGET_ADDER: n.writeback = n.target_address_adder; break;
      case WB_CSR: n.writeback = n.csr_data_out; break;
      case WB_PC_PLUS_4: n.writeback = program_counter_ + 4u; break;
      default: n.writeback = n.alu_output; break;
    }

    const bool integer_file_write_request =
        lui_type || auipc_type || jalr_type || jal_type || op_type ||
        op_imm_type || load_type || csrxxx;
    n.integer_file_write_enable =
        integer_file_write_request && !n.flush && !n.load_pending;
    n.csr_file_write_enable = csrxxx && !n.flush;

    switch (current_state_) {
      case STATE_RESET: n.next_state = STATE_OPERATING; break;
      case STATE_OPERATING:
        n.next_state = n.take_trap
                           ? STATE_TRAP_TAKEN
                           : (n.mret ? STATE_TRAP_RETURN : STATE_OPERATING);
        break;
      case STATE_TRAP_TAKEN: n.next_state = STATE_OPERATING; break;
      case STATE_TRAP_RETURN: n.next_state = STATE_OPERATING; break;
      default: n.next_state = STATE_OPERATING; break;
    }

    n.irq_external_response =
        current_state_ == STATE_TRAP_TAKEN && csr_mcause_code_ == 0xBu;
    n.irq_timer_response =
        current_state_ == STATE_TRAP_TAKEN && csr_mcause_code_ == 0x7u;
    n.irq_software_response =
        current_state_ == STATE_TRAP_TAKEN && csr_mcause_code_ == 0x3u;
    n.irq_fast_response = 0;
    for (int i = 0; i < 16; ++i) {
      if (current_state_ == STATE_TRAP_TAKEN &&
          csr_mcause_code_ == static_cast<std::uint32_t>(i + 16)) {
        n.irq_fast_response |= static_cast<std::uint16_t>(1u << i);
      }
    }
  }

  void update_regs() {
    const Comb& n = c_;
    const bool reset_internal = n.reset_internal;
    const bool ce = n.clock_enable;

    // Every next value is derived from pre-edge registers and from `c_`; no
    // register written below is read below.
    const bool next_reset_reg = reset.read();

    const std::uint32_t next_prev_instruction_address =
        (reset_internal || !ce) ? prev_instruction_address_ : n.instruction_address;
    const bool next_prev_load_request =
        reset_internal ? false : (ce ? n.load_request : prev_load_request_);
    const std::uint32_t next_prev_rw_address =
        reset_internal ? 0u : (ce ? n.o_rw_address : prev_rw_address_);
    const bool next_prev_read_request =
        reset_internal ? false : (ce ? n.o_read_request : prev_read_request_);
    const std::uint32_t next_prev_write_data =
        reset_internal ? 0u : (ce ? n.o_write_data : prev_write_data_);
    const bool next_prev_write_request =
        reset_internal ? false : (ce ? n.o_write_request : prev_write_request_);
    const std::uint8_t next_prev_write_strobe =
        reset_internal ? 0u : (ce ? n.o_write_strobe : prev_write_strobe_);

    const std::uint32_t next_prev_instruction =
        reset_internal ? kNop : n.instruction;
    const std::uint32_t next_program_counter =
        reset_internal ? kBoot
                       : ((ce && !n.load_pending && !n.store_pending)
                              ? n.next_program_counter
                              : program_counter_);

    std::array<std::uint32_t, 32> next_integer_file = integer_file_;
    if (reset_internal) {
      next_integer_file.fill(0);
    } else if (ce && n.integer_file_write_enable) {
      next_integer_file[(n.instruction >> 7) & 0x1Fu] = n.writeback;
    }

    const std::uint32_t next_current_state =
        reset_internal ? STATE_RESET
                       : ((ce || n.interrupt_pending) ? n.next_state
                                                      : current_state_);

    bool next_mstatus_mie = csr_mstatus_mie_;
    bool next_mstatus_mpie = csr_mstatus_mpie_;
    if (reset_internal) {
      next_mstatus_mie = false;
      next_mstatus_mpie = true;
    } else if (ce) {
      if (current_state_ == STATE_TRAP_RETURN) {
        next_mstatus_mie = csr_mstatus_mpie_;
        next_mstatus_mpie = true;
      } else if (current_state_ == STATE_TRAP_TAKEN) {
        next_mstatus_mpie = csr_mstatus_mie_;
        next_mstatus_mie = false;
      } else if (current_state_ == STATE_OPERATING &&
                 ((n.instruction >> 20) == MSTATUS) && n.csr_file_write_enable) {
        next_mstatus_mie = ((n.csr_write_data >> 3) & 1u) != 0;
        next_mstatus_mpie = ((n.csr_write_data >> 7) & 1u) != 0;
      }
    }

    std::uint16_t next_mie_mfie = csr_mie_mfie_;
    bool next_mie_meie = csr_mie_meie_;
    bool next_mie_mtie = csr_mie_mtie_;
    bool next_mie_msie = csr_mie_msie_;
    if (reset_internal) {
      next_mie_mfie = 0;
      next_mie_meie = false;
      next_mie_mtie = false;
      next_mie_msie = false;
    } else if (ce && (n.instruction >> 20) == MIE && n.csr_file_write_enable) {
      next_mie_mfie = static_cast<std::uint16_t>(n.csr_write_data >> 16);
      next_mie_meie = ((n.csr_write_data >> 11) & 1u) != 0;
      next_mie_mtie = ((n.csr_write_data >> 7) & 1u) != 0;
      next_mie_msie = ((n.csr_write_data >> 3) & 1u) != 0;
    }

    std::uint16_t next_mip_mfip = csr_mip_mfip_;
    bool next_mip_meip = csr_mip_meip_;
    bool next_mip_mtip = csr_mip_mtip_;
    bool next_mip_msip = csr_mip_msip_;
    if (reset_internal) {
      next_mip_mfip = 0;
      next_mip_meip = false;
      next_mip_mtip = false;
      next_mip_msip = false;
    } else {
      next_mip_mfip = irq_fast.read();
      next_mip_meip = irq_external.read();
      next_mip_mtip = irq_timer.read();
      next_mip_msip = irq_software.read();
    }

    std::uint32_t next_mepc = csr_mepc_;
    if (reset_internal) {
      next_mepc = 0;
    } else if (ce) {
      if (n.take_trap) {
        next_mepc = program_counter_;
      } else if (current_state_ == STATE_OPERATING &&
                 (n.instruction >> 20) == MEPC && n.csr_file_write_enable) {
        next_mepc = n.csr_write_data & 0xFFFFFFFCu;
      }
    }

    std::uint32_t next_mscratch = csr_mscratch_;
    if (reset_internal) {
      next_mscratch = 0;
    } else if (ce && (n.instruction >> 20) == MSCRATCH && n.csr_file_write_enable) {
      next_mscratch = n.csr_write_data;
    }

    std::uint64_t next_mcycle = csr_mcycle_;
    if (reset_internal) {
      next_mcycle = 0;
    } else if (ce && (n.instruction >> 20) == MCYCLE && n.csr_file_write_enable) {
      next_mcycle = (csr_mcycle_ & 0xFFFFFFFF00000000ull) + n.csr_write_data + 1u;
    } else if (ce && (n.instruction >> 20) == MCYCLEH && n.csr_file_write_enable) {
      next_mcycle =
          (static_cast<std::uint64_t>(n.csr_write_data) << 32) + (csr_mcycle_ & 0xFFFFFFFFu) + 1u;
    } else {
      next_mcycle = csr_mcycle_ + 1u;
    }

    std::uint64_t next_minstret = csr_minstret_;
    if (reset_internal) {
      next_minstret = 0;
    } else if (ce) {
      const std::uint32_t addr = n.instruction >> 20;
      if (addr == MINSTRET && n.csr_file_write_enable) {
        const std::uint64_t base =
            (csr_minstret_ & 0xFFFFFFFF00000000ull) + n.csr_write_data;
        next_minstret =
            (current_state_ == STATE_OPERATING) ? base + 1u : base;
      } else if (addr == MINSTRETH && n.csr_file_write_enable) {
        const std::uint64_t base =
            (static_cast<std::uint64_t>(n.csr_write_data) << 32) +
            (csr_minstret_ & 0xFFFFFFFFu);
        next_minstret =
            (current_state_ == STATE_OPERATING) ? base + 1u : base;
      } else {
        next_minstret = (current_state_ == STATE_OPERATING) ? csr_minstret_ + 1u
                                                            : csr_minstret_;
      }
    }

    const std::uint64_t next_utime = real_time_clock.read();

    std::uint32_t next_mcause = csr_mcause_;
    if (reset_internal) {
      next_mcause = 0;
    } else if (ce) {
      if (current_state_ == STATE_TRAP_TAKEN) {
        next_mcause = (csr_mcause_interrupt_flag_ ? 0x80000000u : 0u) |
                      (csr_mcause_code_ & 0x1Fu);
      } else if (current_state_ == STATE_OPERATING &&
                 (n.instruction >> 20) == MCAUSE && n.csr_file_write_enable) {
        next_mcause = n.csr_write_data;
      }
    }

    std::uint32_t next_mcause_code = csr_mcause_code_;
    bool next_mcause_interrupt_flag = csr_mcause_interrupt_flag_;
    if (reset_internal) {
      next_mcause_code = 0;
      next_mcause_interrupt_flag = false;
    }
    if (ce && current_state_ == STATE_OPERATING) {
      if (n.illegal_instruction) {
        next_mcause_code = 2;
        next_mcause_interrupt_flag = false;
      } else if (n.misaligned_instruction_address) {
        next_mcause_code = 0;
        next_mcause_interrupt_flag = false;
      } else if (n.ecall) {
        next_mcause_code = 11;
        next_mcause_interrupt_flag = false;
      } else if (n.ebreak) {
        next_mcause_code = 3;
        next_mcause_interrupt_flag = false;
      } else if (n.misaligned_store) {
        next_mcause_code = 6;
        next_mcause_interrupt_flag = false;
      } else if (n.misaligned_load) {
        next_mcause_code = 4;
        next_mcause_interrupt_flag = false;
      } else {
        bool found = false;
        for (int i = 0; i < 16 && !found; ++i) {
          if (csr_mstatus_mie_ && ((csr_mie_mfie_ >> i) & 1u) &&
              ((csr_mip_mfip_ >> i) & 1u)) {
            next_mcause_code = static_cast<std::uint32_t>(i + 16);
            next_mcause_interrupt_flag = true;
            found = true;
          }
        }
        if (!found && csr_mstatus_mie_ && csr_mie_meie_ && csr_mip_meip_) {
          next_mcause_code = 11;
          next_mcause_interrupt_flag = true;
        } else if (!found && csr_mstatus_mie_ && csr_mie_msie_ && csr_mip_msip_) {
          next_mcause_code = 3;
          next_mcause_interrupt_flag = true;
        } else if (!found && csr_mstatus_mie_ && csr_mie_mtie_ && csr_mip_mtip_) {
          next_mcause_code = 7;
          next_mcause_interrupt_flag = true;
        }
      }
    }

    const bool misaligned_address_exception =
        n.misaligned_load || n.misaligned_store ||
        n.misaligned_instruction_address;
    std::uint32_t next_mtval = csr_mtval_;
    if (reset_internal) {
      next_mtval = 0;
    } else if (ce) {
      if (n.take_trap) {
        if (misaligned_address_exception) {
          next_mtval = n.target_address_adder;
        } else if (n.ebreak) {
          next_mtval = program_counter_;
        } else {
          next_mtval = 0;
        }
      } else if (current_state_ == STATE_OPERATING &&
                 (n.instruction >> 20) == MTVAL && n.csr_file_write_enable) {
        next_mtval = n.csr_write_data;
      }
    }

    std::uint32_t next_mtvec = csr_mtvec_;
    if (reset_internal) {
      next_mtvec = 0;
    } else if (ce && (n.instruction >> 20) == MTVEC && n.csr_file_write_enable) {
      next_mtvec = (n.csr_write_data & 0xFFFFFFFCu) | (n.csr_write_data & 0x1u);
    }

    // ---- commit ------------------------------------------------------------
    reset_reg_ = next_reset_reg;
    prev_instruction_address_ = next_prev_instruction_address;
    prev_load_request_ = next_prev_load_request;
    prev_rw_address_ = next_prev_rw_address;
    prev_read_request_ = next_prev_read_request;
    prev_write_data_ = next_prev_write_data;
    prev_write_request_ = next_prev_write_request;
    prev_write_strobe_ = next_prev_write_strobe;
    prev_instruction_ = next_prev_instruction;
    program_counter_ = next_program_counter;
    integer_file_ = next_integer_file;
    current_state_ = next_current_state;
    csr_mstatus_mie_ = next_mstatus_mie;
    csr_mstatus_mpie_ = next_mstatus_mpie;
    csr_mie_mfie_ = next_mie_mfie;
    csr_mie_meie_ = next_mie_meie;
    csr_mie_mtie_ = next_mie_mtie;
    csr_mie_msie_ = next_mie_msie;
    csr_mip_mfip_ = next_mip_mfip;
    csr_mip_meip_ = next_mip_meip;
    csr_mip_mtip_ = next_mip_mtip;
    csr_mip_msip_ = next_mip_msip;
    csr_mepc_ = next_mepc;
    csr_mscratch_ = next_mscratch;
    csr_mcycle_ = next_mcycle;
    csr_minstret_ = next_minstret;
    csr_utime_ = next_utime;
    csr_mcause_ = next_mcause;
    csr_mcause_code_ = next_mcause_code;
    csr_mcause_interrupt_flag_ = next_mcause_interrupt_flag;
    csr_mtval_ = next_mtval;
    csr_mtvec_ = next_mtvec;
  }

  void drive_outputs() {
    const Comb& n = c_;
    rw_address.write(n.o_rw_address);
    read_request.write(n.o_read_request);
    write_data.write(n.o_write_data);
    write_strobe.write(n.o_write_strobe);
    write_request.write(n.o_write_request);
    irq_external_response.write(n.irq_external_response);
    irq_timer_response.write(n.irq_timer_response);
    irq_software_response.write(n.irq_software_response);
    irq_fast_response.write(n.irq_fast_response);
    read_data.write(bus.read_data);
    read_response.write(bus.read_response);
    write_response.write(bus.write_response);
  }

  void eval() {
    const BusIn pre{bus.read_data, bus.read_response, bus.write_response};
    compute_comb(pre);
    update_regs();

    // rvx_ram's posedge, driven by the bus the hart presented just before it.
    bus.edge(reset.read(), c_.o_rw_address, c_.o_read_request, c_.o_write_data,
             c_.o_write_strobe, c_.o_write_request);

    const BusIn post{bus.read_data, bus.read_response, bus.write_response};
    compute_comb(post);  // outputs are combinational functions of the new registers
    drive_outputs();
  }
};

}  // namespace rvx_core
}  // namespace cbb_sc
