// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Contract parameterization shared by both companions of the `rvx_core`
// pair.
//
// Source of truth: benchmark/library/contracts/rvx_0004.json
//   modules: rvx_core ...   reset: synchronous active-high
//
// The frozen module is `rvx_core` (benchmark/library/rtl/rvx_core.sv), a
// leaf RV32I machine-mode hart with a bus master interface.  The contract is
// deliberately thin ("RISC-V Wishbone CPU"), so everything the companions model
// comes from the RTL itself.
//
// Testbench-level parameters that the RTL does *not* fix:
//
//   * kMemoryBytes mirrors rvx_ram's default MEMORY_SIZE.  The companion pair
//     models the hart against the same 1-cycle synchronous memory the frozen
//     rvx_ram provides (registered read_data / read_response / write_response),
//     so the core sees the bus timing it was written for.  The memory model
//     lives in the testbench on both sides (tb_*_cycle.cpp and tb_*_cosim.sv)
//     and is byte-for-byte the same policy: out-of-range addresses read zero
//     and are dropped.
//
//   * The program image, the checkpoint addresses and the interrupt policy are
//     stimulus, not contract.
#pragma once

#include <array>
#include <cstdint>
#include <cstddef>

#include "../../common/cbb_sc_common.h"

namespace cbb_sc {
namespace rvx_core {

// Sign-extend the low `bits` bits of `v`.
inline std::uint32_t sext(std::uint32_t v, int bits) {
  const std::uint32_t m = std::uint32_t{1} << (bits - 1);
  return (v ^ m) - m;
}

struct Params {
  static constexpr std::uint32_t kBootAddress = 0x00000000u;
  // rvx_ram MEMORY_SIZE default.
  static constexpr std::uint32_t kMemoryBytes = 8192u;
  static constexpr int kMemoryWords = static_cast<int>(kMemoryBytes / 4u);
  // Synchronous active-high reset, held for two edges before the first fetch.
  static constexpr int kResetCycles = 3;
  // Cycles of free running after the trailing reset pulse.
  static constexpr int kFreeRunCycles = 60;
  static constexpr int kHaltCycles = 4;
  // real_time_clock ramp (the core only samples it into csr_utime).
  static constexpr std::uint64_t kRtcBase = 0x1000u;
  static constexpr std::uint64_t kRtcStep = 7u;
};

// --------------------------------------------------------------------------
// Program image
// --------------------------------------------------------------------------
//
// Seven short hand-assembled RV32I programs, laid out at fixed addresses and
// chained by a `jal x0, <next>`.  Each program's successor address is a
// checkpoint: when the hart's PC reaches it, the architectural state of M_P is
// compared against M_A.
//
//   0x000  arithmetic / logic / shifts / lui / auipc
//   0x100  trap handler (advances mepc for synchronous traps, plain mret for
//          interrupts)
//   0x200  loads and stores, all widths, signed and unsigned, three misaligned
//          accesses that must trap
//   0x300  branches (taken / not-taken / backward) and jal / jalr, including a
//          jal to a misaligned target
//   0x400  CSR read / write / set / clear / immediate, ecall, ebreak, counter
//          reads
//   0x500  illegal instructions (unknown opcode, illegal OP), fence
//   0x600  external interrupt: mie.meie then mstatus.mie, trap, mret
//   0x700  tail: store and spin
//
// 0x1200 is the data area.

struct ImageWord {
  std::uint32_t addr;
  std::uint32_t data;
};

inline constexpr ImageWord kProgramImage[] = {
    {0x00000000u, 0x00001f37u},
    {0x00000004u, 0x200f0f13u},
    {0x00000008u, 0x10000e13u},
    {0x0000000cu, 0x305e1073u},
    {0x00000010u, 0x00a00093u},
    {0x00000014u, 0xffd00113u},
    {0x00000018u, 0x002081b3u},
    {0x0000001cu, 0x40208233u},
    {0x00000020u, 0x0020f2b3u},
    {0x00000024u, 0x0020e333u},
    {0x00000028u, 0x0020c3b3u},
    {0x0000002cu, 0x00209433u},
    {0x00000030u, 0x0020d4b3u},
    {0x00000034u, 0x4020d533u},
    {0x00000038u, 0x0020a5b3u},
    {0x0000003cu, 0x0020b633u},
    {0x00000040u, 0x00100693u},
    {0x00000044u, 0x01f69713u},
    {0x00000048u, 0x01f75793u},
    {0x0000004cu, 0x40175813u},
    {0x00000050u, 0x123458b7u},
    {0x00000054u, 0x00001917u},
    {0x00000058u, 0xfff12993u},
    {0x0000005cu, 0x00113a13u},
    {0x00000060u, 0x00f0fa93u},
    {0x00000064u, 0x0100eb13u},
    {0x00000068u, 0x0ff0cb93u},
    {0x0000006cu, 0x1940006fu},
    {0x00000100u, 0x34202d73u},
    {0x00000104u, 0x000d4863u},
    {0x00000108u, 0x34102df3u},
    {0x0000010cu, 0x004d8d93u},
    {0x00000110u, 0x341d9073u},
    {0x00000114u, 0x30200073u},
    {0x00000200u, 0x000f0093u},
    {0x00000204u, 0x12300113u},
    {0x00000208u, 0x0020a023u},
    {0x0000020cu, 0x0000a183u},
    {0x00000210u, 0xfff00213u},
    {0x00000214u, 0x00408223u},
    {0x00000218u, 0x00408283u},
    {0x0000021cu, 0x0040c303u},
    {0x00000220u, 0x00409423u},
    {0x00000224u, 0x00809383u},
    {0x00000228u, 0x0080d403u},
    {0x0000022cu, 0x0040a623u},
    {0x00000230u, 0x00c0a483u},
    {0x00000234u, 0x002081a3u},
    {0x00000238u, 0x0010a503u},
    {0x0000023cu, 0x00509583u},
    {0x00000240u, 0x004092a3u},
    {0x00000244u, 0x0bc0006fu},
    {0x00000300u, 0x00500093u},
    {0x00000304u, 0x00500113u},
    {0x00000308u, 0x00208463u},
    {0x0000030cu, 0x7ff00193u},
    {0x00000310u, 0x00209463u},
    {0x00000314u, 0x00100213u},
    {0x00000318u, 0x00300293u},
    {0x0000031cu, 0xfff28293u},
    {0x00000320u, 0xfe029ee3u},
    {0x00000324u, 0xfff00313u},
    {0x00000328u, 0x00100393u},
    {0x0000032cu, 0x00734463u},
    {0x00000330u, 0x7ee00413u},
    {0x00000334u, 0x00737463u},
    {0x00000338u, 0x00200493u},
    {0x0000033cu, 0x0063e463u},
    {0x00000340u, 0x7dd00513u},
    {0x00000344u, 0x0063d463u},
    {0x00000348u, 0x00300593u},
    {0x0000034cu, 0x0080066fu},
    {0x00000350u, 0x7cc00693u},
    {0x00000354u, 0x00000717u},
    {0x00000358u, 0x01070713u},
    {0x0000035cu, 0x000707e7u},
    {0x00000360u, 0x7bb00813u},
    {0x00000364u, 0x002008efu},
    {0x00000368u, 0x05a00913u},
    {0x0000036cu, 0x06b00993u},
    {0x00000370u, 0x0900006fu},
    {0x00000400u, 0x12300093u},
    {0x00000404u, 0x34009173u},
    {0x00000408u, 0x340021f3u},
    {0x0000040cu, 0x0f000213u},
    {0x00000410u, 0x340222f3u},
    {0x00000414u, 0x34023373u},
    {0x00000418u, 0x3403d073u},
    {0x0000041cu, 0x340023f3u},
    {0x00000420u, 0x30102473u},
    {0x00000424u, 0xf12024f3u},
    {0x00000428u, 0xf1302573u},
    {0x0000042cu, 0x300025f3u},
    {0x00000430u, 0x30502673u},
    {0x00000434u, 0x30561073u},
    {0x00000438u, 0x00000073u},
    {0x0000043cu, 0x342026f3u},
    {0x00000440u, 0x34102773u},
    {0x00000444u, 0x343027f3u},
    {0x00000448u, 0x00100073u},
    {0x0000044cu, 0x34202873u},
    {0x00000450u, 0xc0002073u},
    {0x00000454u, 0xc0102073u},
    {0x00000458u, 0xc0202073u},
    {0x0000045cu, 0xc8002073u},
    {0x00000460u, 0xc8102073u},
    {0x00000464u, 0xc8202073u},
    {0x00000468u, 0x007f2023u},
    {0x0000046cu, 0x0940006fu},
    {0x00000500u, 0x00000000u},
    {0x00000504u, 0x342020f3u},
    {0x00000508u, 0x34102173u},
    {0x0000050cu, 0xffffffffu},
    {0x00000510u, 0x342021f3u},
    {0x00000514u, 0x0000000fu},
    {0x00000518u, 0x022082b3u},
    {0x0000051cu, 0x00003403u},
    {0x00000520u, 0x00003023u},
    {0x00000524u, 0x34202373u},
    {0x00000528u, 0x07700393u},
    {0x0000052cu, 0x0d40006fu},
    {0x00000600u, 0x000010b7u},
    {0x00000604u, 0x0010d093u},
    {0x00000608u, 0x30409073u},
    {0x0000060cu, 0x30402173u},
    {0x00000610u, 0x00800193u},
    {0x00000614u, 0x30019073u},
    {0x00000618u, 0x01100213u},
    {0x0000061cu, 0x02200293u},
    {0x00000620u, 0x03300313u},
    {0x00000624u, 0x00120213u},
    {0x00000628u, 0x342023f3u},
    {0x0000062cu, 0x30002473u},
    {0x00000630u, 0x341024f3u},
    {0x00000634u, 0x23400513u},
    {0x00000638u, 0x0c80006fu},
    {0x00000700u, 0x5a500093u},
    {0x00000704u, 0x001f2223u},
    {0x00000708u, 0x0000006fu},
};

inline constexpr int kImageWords =
    static_cast<int>(sizeof(kProgramImage) / sizeof(kProgramImage[0]));

// Successor addresses of the seven programs; each is also an M_A/M_P checkpoint.
inline constexpr std::uint32_t kCheckpoints[] = {
    0x00000200u, 0x00000300u, 0x00000400u,
    0x00000500u, 0x00000600u, 0x00000700u,
};
inline constexpr int kCheckpointCount =
    static_cast<int>(sizeof(kCheckpoints) / sizeof(kCheckpoints[0]));

// Stimulus window of program 0x600.  irq_external is asserted while the hart is
// inside [kIrqWindowLo, kIrqWindowHi) and dropped for good once an interrupt
// trap has been taken.  Both companions apply exactly this policy.
inline constexpr std::uint32_t kIrqWindowLo = 0x00000604u;
inline constexpr std::uint32_t kIrqWindowHi = 0x00000700u;
// 0x604 is the `csrw mie` instruction; 0x614 is `csrw mstatus` and the trap is
// taken on the instruction after it (0x618).  mepc comes out as 0x61c, not
// 0x618: the RTL re-writes mepc on the STATE_TRAP_TAKEN cycle while
// mstatus.mie is still set.  See pair.json -> contract_deviations.
inline constexpr std::uint32_t kIrqMepcExpected = 0x0000061cu;

// --------------------------------------------------------------------------
// Memory model: the frozen rvx_ram, expressed once for both testbenches.
// --------------------------------------------------------------------------
//
// rvx_ram registers read_data, read_response and write_response, so the hart
// sees a one-cycle read latency; that latency is what makes the core's
// "instruction_address = next_program_counter" prefetch correct, so the pair
// must not model a combinational memory.
struct RvxMemory {
  std::array<std::uint32_t, Params::kMemoryWords> ram{};
  bool reset_reg = true;
  std::uint32_t read_data = 0;
  bool read_response = false;
  bool write_response = false;

  void reset_memory() {
    ram.fill(0x00000013u);  // NOP fill, as `$readmemh` leaves the rest
    reset_reg = true;
    read_data = 0;
    read_response = false;
    write_response = false;
  }

  // Word read with the same out-of-range policy as rvx_ram (invalid addresses
  // read zero).
  std::uint32_t read_word(std::uint32_t addr) const {
    return addr >= Params::kMemoryBytes ? 0u : ram[addr >> 2];
  }

  void load_image() {
    for (int i = 0; i < kImageWords; ++i) {
      ram[kProgramImage[i].addr >> 2] = kProgramImage[i].data;
    }
  }

  // One clock edge, driven from the bus values the hart presented *during* the
  // cycle that just ended.  Non-blocking semantics: the read samples the old
  // array, the write lands afterwards.
  void edge(bool reset, std::uint32_t rw_address, bool read_request,
            std::uint32_t write_data, std::uint8_t write_strobe,
            bool write_request) {
    const bool reset_internal = reset | reset_reg;
    const bool invalid = rw_address >= Params::kMemoryBytes;
    const std::uint32_t next_read =
        (reset_internal || invalid) ? 0u : ram[rw_address >> 2];
    if (write_request && !invalid) {
      // The hart already places each store byte in its lane and selects the
      // matching strobe, exactly as rvx_ram expects.
      const std::size_t index = rw_address >> 2;
      for (int byte = 0; byte < 4; ++byte) {
        if ((write_strobe >> byte) & 1u) {
          const std::uint32_t mask = 0xFFu << (8 * byte);
          ram[index] = (ram[index] & ~mask) | (write_data & mask);
        }
      }
    }
    read_data = next_read;
    read_response = read_request;
    write_response = write_request;
    reset_reg = reset;
  }
};

// --------------------------------------------------------------------------
// Architectural snapshot compared at every checkpoint.
// --------------------------------------------------------------------------
struct RvxSnapshot {
  std::uint32_t pc = 0;
  std::array<std::uint32_t, 32> x{};
  std::uint32_t mstatus = 0;
  std::uint32_t mie = 0;
  std::uint32_t mtvec = 0;
  std::uint32_t mepc = 0;
  std::uint32_t mcause = 0;
  std::uint32_t mtval = 0;
  std::uint32_t mscratch = 0;
};

// Text format of build/stim.txt (written by the SystemC testbench, replayed by
// the Verilog co-simulation harness):
//
//   # image <N>
//   <addr> <data>            x N     (program image, hex)
//   # cycles <M>
//   <rst> <halt> <irq_e> <irq_t> <irq_s> <irq_fast> <rtc>   x M
//
// Text format of build/sc_out.txt:
//
//   # cycles <M>
//   <rw_addr> <read_req> <read_data> <read_resp> <write_data> <write_strobe>
//   <write_req> <write_resp> <pc> <x1> .. <x31>
//   <mstatus> <mie> <mtvec> <mepc> <mcause> <mtval> <mscratch>
//   <irq_ext_rsp> <irq_timer_rsp> <irq_sw_rsp> <irq_fast_rsp>            x M
inline constexpr int kObservedFields = 51;

}  // namespace rvx_core
}  // namespace cbb_sc
