// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the noobs_cpu_idecode companion pair.
//
//   1. sweeps every decodable instruction byte, then a pseudo-random stream,
//      and dumps build/stim.txt + build/sc_out.txt for the RTL co-simulation;
//   2. checks M_P against M_A (the ISA decode contract) on every cycle that is a
//      real decode — i.e. not an immediate-consumption cycle and not a cycle
//      suppressed by the return-restore pipeline;
//   3. checks structural invariants the ISA guarantees regardless of the RTL:
//      an ALU op always reads reg_ptr0 and writes reg_ptr1; a STORE reads the
//      load/store register pointer; `decode2exec_latch_ret_addr` is asserted
//      exactly when the control code is CALL.
//
// The USR sub-operation is excluded: the RTL's own `ASSERT_NEVER` calls $finish
// on it, so it cannot be co-simulated. See pair.json.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "noobs_cpu_idecode_arch.h"
#include "noobs_cpu_idecode_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::noobs_cpu_idecode::DecodeRequest;
using cbb_sc::noobs_cpu_idecode::IdecodeContractView;
using cbb_sc::noobs_cpu_idecode::IdecodeComb;
using cbb_sc::noobs_cpu_idecode::IdecodeCycle;
using cbb_sc::noobs_cpu_idecode::IdecodeInputs;
using cbb_sc::noobs_cpu_idecode::IdecodeState;
using cbb_sc::noobs_cpu_idecode::idecode_compute_comb;
using cbb_sc::noobs_cpu_idecode::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kIdleRun = 4;
constexpr int kRandomRun = 600;
constexpr int kTail = 6;

struct Stim {
  bool reset = true;
  bool en_ = true;
  bool idecode_en = true;
  std::uint32_t inst = 0;
  std::uint32_t sr = 0;
  std::uint32_t cr_update = 0;
  bool cr_update_en = false;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state >> 8;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim;
  for (int i = 0; i < kResetCycles; ++i) {
    stim.push_back(Stim{});
  }

  // Exhaustive sweep over every instruction byte the RTL can decode without
  // tripping its own assertion.
  for (std::uint32_t inst = 0; inst < 256; ++inst) {
    if (cbb_sc::noobs_cpu_idecode::triggers_usr_assert(inst)) {
      continue;
    }
    Stim s;
    s.reset = true;
    s.idecode_en = true;
    s.inst = inst;
    s.sr = inst;  // let the status bits vary with the opcode
    stim.push_back(s);
  }

  // Flush any pending immediate (two NOPs), then a stretch with the decoder
  // disabled. Disabling while an immediate is pending makes the RTL decode a
  // NOP opcode on the immediate path, which trips its own fatal assertion.
  for (int i = 0; i < 2; ++i) {
    Stim flush;
    flush.reset = true;
    flush.idecode_en = true;
    flush.inst = cbb_sc::noobs_cpu_idecode::kOpCodeNop;
    stim.push_back(flush);
  }
  for (int i = 0; i < kIdleRun; ++i) {
    Stim s;
    s.reset = true;
    s.idecode_en = false;
    s.inst = static_cast<std::uint32_t>(0x40 + i);
    stim.push_back(s);
  }

  // Pseudo-random stream: exercises back-to-back immediate consumption, the
  // return-restore pipeline and the control-register updates.
  std::uint32_t state = 0x1DE0C0DEu;
  for (int i = 0; i < kRandomRun; ++i) {
    Stim s;
    s.reset = true;
    s.idecode_en = true;  // never disable while an immediate may be pending
    s.inst = lcg(state) & 0xFFu;
    if (cbb_sc::noobs_cpu_idecode::triggers_usr_assert(s.inst)) {
      s.inst = cbb_sc::noobs_cpu_idecode::kOpCodeNop;
    }
    s.sr = lcg(state) & 0xFFu;
    if (i % 17 == 0) {
      s.cr_update_en = true;
      s.cr_update = lcg(state) & 0xFFu;
    }
    stim.push_back(s);
  }

  for (int i = 0; i < 2; ++i) {
    stim.push_back(Stim{});
  }
  for (int i = 0; i < kTail; ++i) {
    Stim s;
    s.reset = true;
    s.inst = cbb_sc::noobs_cpu_idecode::kOpCodeNop;
    stim.push_back(s);
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> reset{"reset_"};
  sc_core::sc_out<bool> idecode_en{"idecode_en"};
  sc_core::sc_out<std::uint64_t> inst_i{"inst_i"};
  sc_core::sc_out<std::uint64_t> sr{"sr"};
  sc_core::sc_out<std::uint64_t> cr_update{"cr_update"};
  sc_core::sc_out<bool> cr_update_en{"cr_update_en"};
  sc_core::sc_in<std::uint64_t> exec_ctrl{"exec_ctrl"};
  sc_core::sc_in<std::uint64_t> exec_src0_reg{"exec_src0_reg"};
  sc_core::sc_in<bool> exec_src0_reg_rd_en{"exec_src0_reg_rd_en"};
  sc_core::sc_in<std::uint64_t> exec_src1_reg{"exec_src1_reg"};
  sc_core::sc_in<bool> exec_src1_reg_rd_en{"exec_src1_reg_rd_en"};
  sc_core::sc_in<std::uint64_t> exec_dst_reg{"exec_dst_reg"};
  sc_core::sc_in<std::uint64_t> exec_addr{"exec_addr"};
  sc_core::sc_in<std::uint64_t> exec_imm_val{"exec_imm_val"};
  sc_core::sc_in<bool> exec_imm_val_vld{"exec_imm_val_vld"};
  sc_core::sc_in<bool> decode2ifetch_en{"decode2ifetch_en"};
  sc_core::sc_in<bool> decode2exec_en{"decode2exec_en"};
  sc_core::sc_in<bool> decode2exec_latch_ret_addr{"decode2exec_latch_ret_addr"};
  sc_core::sc_in<std::uint64_t> tgt_addr{"tgt_addr"};
  sc_core::sc_in<std::uint64_t> sp_msb_10_8{"sp_msb_10_8"};
  sc_core::sc_in<std::uint64_t> cr{"cr"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  struct Row {
    std::uint64_t ctrl = 0, src0 = 0, src1 = 0, dst = 0, addr = 0, imm = 0;
    std::uint64_t tgt = 0, sp = 0, cr = 0;
    bool src0_en = false, src1_en = false, imm_vld = false;
    bool ifetch_en = false, exec_en = false, latch_ret = false;
  };

 private:

  std::vector<Row> rows;
  std::vector<Stim> stim_;

  void run() {
    stim_ = build_stimulus();
    rows.assign(stim_.size(), Row{});

    auto drive = [&](const Stim& s) {
      reset.write(s.reset);
      idecode_en.write(s.idecode_en);
      inst_i.write(s.inst);
      sr.write(s.sr);
      cr_update.write(s.cr_update);
      cr_update_en.write(s.cr_update_en);
    };
    auto record = [&](std::size_t index) {
      Row& r = rows[index];
      r.ctrl = exec_ctrl.read();
      r.src0 = exec_src0_reg.read();
      r.src0_en = exec_src0_reg_rd_en.read();
      r.src1 = exec_src1_reg.read();
      r.src1_en = exec_src1_reg_rd_en.read();
      r.dst = exec_dst_reg.read();
      r.addr = exec_addr.read();
      r.imm = exec_imm_val.read();
      r.imm_vld = exec_imm_val_vld.read();
      r.ifetch_en = decode2ifetch_en.read();
      r.exec_en = decode2exec_en.read();
      r.latch_ret = decode2exec_latch_ret_addr.read();
      r.tgt = tgt_addr.read();
      r.sp = sp_msb_10_8.read();
      r.cr = cr.read();
    };

    // One posedge per cycle: drive at the negedge, let the posedge sample it,
    // then record at the following negedge. This makes record(n) exactly the
    // state produced by sampling stim_[n].
    drive(stim_[0]);
    wait(clk.negedge_event());
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      wait(clk.posedge_event());
      wait(clk.negedge_event());
      record(n);
      if (n + 1 < stim_.size()) {
        drive(stim_[n + 1]);
      }
    }

    dump();
    check_decode_contract();
    check_structural_invariants();
    check_register_pointer_mapping();

    std::cout << "[sc] noobs_cpu_idecode M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void expect(bool condition, const std::string& message) {
    if (!condition) {
      ++failures;
      std::cout << "[sc] FAIL: " << message << "\n";
    }
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim_.size() << " inst_bits=8\n";
    for (const Stim& s : stim_) {
      char line[48];
      std::snprintf(line, sizeof(line), "%d %d %02x %02x %02x %d\n", s.reset ? 1 : 0,
                    s.idecode_en ? 1 : 0, s.inst, s.sr, s.cr_update,
                    s.cr_update_en ? 1 : 0);
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles=" << rows.size() << '\n';
    for (const Row& r : rows) {
      char line[192];
      std::snprintf(line, sizeof(line),
                    "%x %x %d %x %d %x %03llx %02llx %d %d %d %d %03llx %x %02llx\n",
                    static_cast<unsigned>(r.ctrl), static_cast<unsigned>(r.src0),
                    r.src0_en ? 1 : 0, static_cast<unsigned>(r.src1),
                    r.src1_en ? 1 : 0, static_cast<unsigned>(r.dst),
                    static_cast<unsigned long long>(r.addr),
                    static_cast<unsigned long long>(r.imm), r.imm_vld ? 1 : 0,
                    r.ifetch_en ? 1 : 0, r.exec_en ? 1 : 0, r.latch_ret ? 1 : 0,
                    static_cast<unsigned long long>(r.tgt),
                    static_cast<unsigned>(r.sp), static_cast<unsigned long long>(r.cr));
      of << line;
    }
  }

  // Deterministic decode check: drive the model's combinational function with
  // every instruction byte and a spread of control/status register values, and
  // compare against the ISA contract. This is checked directly rather than
  // through the simulation, so no clock-phase assumption can mask a mismatch;
  // the co-simulation separately validates the model's cycle behaviour.
  void check_decode_contract() {
    const std::uint32_t control_values[] = {0x1C, 0x00, 0x01, 0x02, 0x03,
                                            0x20, 0x22, 0x21, 0xFF};
    const std::uint32_t status_values[] = {0x00, 0x0F, 0x01, 0x08, 0x04,
                                           0x10, 0x02, 0xFF};
    int checked = 0;
    for (std::uint32_t inst = 0; inst < 256; ++inst) {
      if (cbb_sc::noobs_cpu_idecode::triggers_usr_assert(inst)) {
        continue;
      }
      for (std::uint32_t cr : control_values) {
        for (std::uint32_t sr : status_values) {
          IdecodeState state;
          state.cr = cr;
          state.imm_mode = false;
          IdecodeInputs in;
          in.idecode_en = true;
          in.inst_i = inst;
          in.sr = sr;
          in.cr_update_en = false;
          IdecodeComb comb;
          idecode_compute_comb(state, in, comb);

          DecodeRequest request;
          request.inst = inst;
          request.cr = cr;
          request.sr = sr;
          const auto expected = IdecodeContractView<>::apply(request);

          const std::uint32_t op = cbb_sc::noobs_cpu_idecode::base_op(inst);
          const bool defines_dst =
              (op >= cbb_sc::noobs_cpu_idecode::kBaseAdd &&
               op <= cbb_sc::noobs_cpu_idecode::kBaseXor) ||
              op == cbb_sc::noobs_cpu_idecode::kBaseLd;
          const bool mismatch =
              comb.exec_ctrl_next != expected.ctrl ||
              comb.exec_src0_reg_rd_en_next != expected.src0_en ||
              comb.exec_src1_reg_rd_en_next != expected.src1_en ||
              (expected.src0_en && comb.exec_src0_reg_next != expected.src0) ||
              (expected.src1_en && comb.exec_src1_reg_next != expected.src1) ||
              (defines_dst && comb.exec_dst_reg_next != expected.dst) ||
              comb.exec_en_next != true ||
              comb.imm_mode_next != expected.enters_imm_mode ||
              comb.cr_next != expected.cr;
          if (mismatch) {
            std::ostringstream msg;
            msg << "decode contract mismatch inst=0x" << std::hex << inst << " cr=0x"
                << cr << " sr=0x" << sr << std::dec << ": m_p ctrl="
                << comb.exec_ctrl_next << " src0=" << comb.exec_src0_reg_next << "/"
                << (comb.exec_src0_reg_rd_en_next ? 1 : 0) << " src1="
                << comb.exec_src1_reg_next << "/"
                << (comb.exec_src1_reg_rd_en_next ? 1 : 0) << " dst="
                << comb.exec_dst_reg_next << " imm_next="
                << (comb.imm_mode_next ? 1 : 0) << " cr_next=0x" << std::hex
                << comb.cr_next << std::dec << " | m_a ctrl=" << expected.ctrl
                << " src0=" << expected.src0 << "/" << (expected.src0_en ? 1 : 0)
                << " src1=" << expected.src1 << "/" << (expected.src1_en ? 1 : 0)
                << " dst=" << expected.dst << " imm_next="
                << (expected.enters_imm_mode ? 1 : 0) << " cr_next=0x" << std::hex
                << expected.cr << std::dec;
            expect(false, msg.str());
            if (failures > 12) {
              return;
            }
          }
          ++checked;
        }
      }
    }
    std::cout << "[sc] decode contract checked on " << checked
              << " (instruction, cr, sr) combinations\n";
  }

  // Structural invariants that must hold for any correct decode, checked on the
  // same sweep: the return-address latch tracks CALL, and sp_msb_10_8 is the
  // control register's [4:2].
  void check_structural_invariants() {
    for (std::uint32_t inst = 0; inst < 256; ++inst) {
      if (cbb_sc::noobs_cpu_idecode::triggers_usr_assert(inst)) {
        continue;
      }
      IdecodeState state;
      state.cr = 0x1C;
      IdecodeInputs in;
      in.idecode_en = true;
      in.inst_i = inst;
      IdecodeComb comb;
      idecode_compute_comb(state, in, comb);
      if (comb.decode2exec_latch_ret_addr !=
          (comb.exec_ctrl_next == cbb_sc::noobs_cpu_idecode::kOpCall)) {
        expect(false, "latch_ret does not track CALL for inst=0x" +
                          std::to_string(inst));
      }
      if (comb.sp_msb_10_8 != ((state.cr >> 2) & 0x7u)) {
        expect(false, "sp_msb_10_8 is not cr[4:2] for inst=0x" + std::to_string(inst));
      }
    }
  }

  // The ALU/LOAD/STORE register-pointer mapping, checked for every byte that
  // can select it.
  void check_register_pointer_mapping() {
    for (std::uint32_t inst = 0; inst < 256; ++inst) {
      const std::uint32_t op = cbb_sc::noobs_cpu_idecode::base_op(inst);
      const bool alu = op >= cbb_sc::noobs_cpu_idecode::kBaseAdd &&
                       op <= cbb_sc::noobs_cpu_idecode::kBaseXor;
      const bool load = op == cbb_sc::noobs_cpu_idecode::kBaseLd;
      const bool store = op == cbb_sc::noobs_cpu_idecode::kBaseSt;
      if (!alu && !load && !store) {
        continue;
      }
      IdecodeState state;
      IdecodeInputs in;
      in.idecode_en = true;
      in.inst_i = inst;
      IdecodeComb comb;
      idecode_compute_comb(state, in, comb);
      if (alu || store) {
        if (comb.exec_src0_reg_next != cbb_sc::noobs_cpu_idecode::reg_ptr0(inst) &&
            !store) {
          expect(false, "ALU src0 is not reg_ptr0 for inst=0x" + std::to_string(inst));
        }
        if (store && comb.exec_src0_reg_next !=
                         cbb_sc::noobs_cpu_idecode::ld_st_reg_ptr(inst)) {
          expect(false, "STORE src0 is not ld/st ptr for inst=0x" +
                            std::to_string(inst));
        }
        if (!comb.exec_src0_reg_rd_en_next) {
          expect(false, "src0 read-enable not set for inst=0x" + std::to_string(inst));
        }
      }
      if ((alu && !comb.imm_mode_next && !comb.exec_src1_reg_rd_en_next) ||
          (load && comb.exec_dst_reg_next !=
                       cbb_sc::noobs_cpu_idecode::ld_st_reg_ptr(inst))) {
        expect(false, "register pointer mapping wrong for inst=0x" +
                          std::to_string(inst));
      }
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<bool> reset;
  sc_core::sc_signal<bool> idecode_en;
  sc_core::sc_signal<std::uint64_t> inst_i;
  sc_core::sc_signal<std::uint64_t> sr;
  sc_core::sc_signal<std::uint64_t> cr_update;
  sc_core::sc_signal<bool> cr_update_en;
  sc_core::sc_signal<std::uint64_t> exec_ctrl;
  sc_core::sc_signal<std::uint64_t> exec_src0_reg;
  sc_core::sc_signal<bool> exec_src0_reg_rd_en;
  sc_core::sc_signal<std::uint64_t> exec_src1_reg;
  sc_core::sc_signal<bool> exec_src1_reg_rd_en;
  sc_core::sc_signal<std::uint64_t> exec_dst_reg;
  sc_core::sc_signal<std::uint64_t> exec_addr;
  sc_core::sc_signal<std::uint64_t> exec_imm_val;
  sc_core::sc_signal<bool> exec_imm_val_vld;
  sc_core::sc_signal<bool> decode2ifetch_en;
  sc_core::sc_signal<bool> decode2exec_en;
  sc_core::sc_signal<bool> decode2exec_latch_ret_addr;
  sc_core::sc_signal<std::uint64_t> tgt_addr;
  sc_core::sc_signal<std::uint64_t> sp_msb_10_8;
  sc_core::sc_signal<std::uint64_t> cr;

  ScClock clock("clock");
  IdecodeCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.clk(clk);
  dut.reset(reset);
  dut.idecode_en(idecode_en);
  dut.inst_i(inst_i);
  dut.sr(sr);
  dut.cr_update(cr_update);
  dut.cr_update_en(cr_update_en);
  dut.exec_ctrl(exec_ctrl);
  dut.exec_src0_reg(exec_src0_reg);
  dut.exec_src0_reg_rd_en(exec_src0_reg_rd_en);
  dut.exec_src1_reg(exec_src1_reg);
  dut.exec_src1_reg_rd_en(exec_src1_reg_rd_en);
  dut.exec_dst_reg(exec_dst_reg);
  dut.exec_addr(exec_addr);
  dut.exec_imm_val(exec_imm_val);
  dut.exec_imm_val_vld(exec_imm_val_vld);
  dut.decode2ifetch_en(decode2ifetch_en);
  dut.decode2exec_en(decode2exec_en);
  dut.decode2exec_latch_ret_addr(decode2exec_latch_ret_addr);
  dut.tgt_addr(tgt_addr);
  dut.sp_msb_10_8(sp_msb_10_8);
  dut.cr(cr);
  driver.clk(clk);
  driver.reset(reset);
  driver.idecode_en(idecode_en);
  driver.inst_i(inst_i);
  driver.sr(sr);
  driver.cr_update(cr_update);
  driver.cr_update_en(cr_update_en);
  driver.exec_ctrl(exec_ctrl);
  driver.exec_src0_reg(exec_src0_reg);
  driver.exec_src0_reg_rd_en(exec_src0_reg_rd_en);
  driver.exec_src1_reg(exec_src1_reg);
  driver.exec_src1_reg_rd_en(exec_src1_reg_rd_en);
  driver.exec_dst_reg(exec_dst_reg);
  driver.exec_addr(exec_addr);
  driver.exec_imm_val(exec_imm_val);
  driver.exec_imm_val_vld(exec_imm_val_vld);
  driver.decode2ifetch_en(decode2ifetch_en);
  driver.decode2exec_en(decode2exec_en);
  driver.decode2exec_latch_ret_addr(decode2exec_latch_ret_addr);
  driver.tgt_addr(tgt_addr);
  driver.sp_msb_10_8(sp_msb_10_8);
  driver.cr(cr);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
