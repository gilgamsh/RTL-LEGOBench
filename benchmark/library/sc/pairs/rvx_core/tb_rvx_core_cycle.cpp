// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the rvx_core companion pair.
//
//   1. drives M_P through a fixed stimulus (seven chained RV32I programs, a
//      trailing reset pulse, a halt window), modelling the frozen rvx_ram on
//      the bus, and dumps build/stim.txt + build/sc_out.txt;
//   2. at every program checkpoint it runs M_A -- an independent RV32I
//      interpreter -- and requires PC, x1..x31, the trap CSRs and the whole
//      8 KiB memory image to match M_P's architectural state;
//   3. checks the things the stimulus is supposed to provoke: every checkpoint
//      reached, the external interrupt actually taken with mepc at the
//      instruction after `csrw mstatus`, and halt really freezing the PC.
//
// Cycle convention (shared with tb_rvx_core_cosim.sv): inputs are driven
// at a clk negedge, registers commit at the next posedge, outputs are sampled
// at the following negedge.  The memory model runs at the negedge too, because
// rvx_ram's read_data/read_response/write_response are registered: what the
// hart presents during cycle n is what the memory latches at the end of it.
#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "rvx_core_arch.h"
#include "rvx_core_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_core::ArchInputs;
using cbb_sc::rvx_core::kCheckpointCount;
using cbb_sc::rvx_core::kCheckpoints;
using cbb_sc::rvx_core::kObservedFields;
using cbb_sc::rvx_core::Params;
using cbb_sc::rvx_core::RvxCoreArch;
using cbb_sc::rvx_core::RvxCoreCycle;
using cbb_sc::rvx_core::RvxMemory;
using cbb_sc::rvx_core::RvxSnapshot;

namespace {

using Obs = std::array<std::uint32_t, kObservedFields>;

struct Stim {
  bool reset = false;
  bool halt = false;
  bool irq_external = false;
  bool irq_timer = false;
  bool irq_software = false;
  std::uint16_t irq_fast = 0;
  std::uint64_t rtc = 0;
};

// The stimulus policy for the external interrupt, applied identically by both
// models: asserted while the hart executes the 0x600 program's setup, dropped
// for good once an interrupt trap has been taken.
bool irq_policy(std::uint32_t pc, bool acked) {
  return !acked && pc >= cbb_sc::rvx_core::kIrqWindowLo && pc < cbb_sc::rvx_core::kIrqWindowHi;
}

struct Capture {
  bool taken = false;
  RvxSnapshot snap;
  std::vector<std::uint32_t> ram;
};

}  // namespace

SC_MODULE(RvxCycleDriver) {
  sc_core::sc_in<bool> clock{"clock"};

  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<bool> halt{"halt"};
  sc_core::sc_out<bool> irq_external{"irq_external"};
  sc_core::sc_out<bool> irq_timer{"irq_timer"};
  sc_core::sc_out<bool> irq_software{"irq_software"};
  sc_core::sc_out<std::uint16_t> irq_fast{"irq_fast"};
  sc_core::sc_out<std::uint64_t> real_time_clock{"real_time_clock"};

  sc_core::sc_in<std::uint32_t> rw_address{"rw_address"};
  sc_core::sc_in<std::uint32_t> read_data{"read_data"};
  sc_core::sc_in<bool> read_request{"read_request"};
  sc_core::sc_in<bool> read_response{"read_response"};
  sc_core::sc_in<std::uint32_t> write_data{"write_data"};
  sc_core::sc_in<std::uint8_t> write_strobe{"write_strobe"};
  sc_core::sc_in<bool> write_request{"write_request"};
  sc_core::sc_in<bool> write_response{"write_response"};

  sc_core::sc_in<bool> irq_external_response{"irq_external_response"};
  sc_core::sc_in<bool> irq_timer_response{"irq_timer_response"};
  sc_core::sc_in<bool> irq_software_response{"irq_software_response"};
  sc_core::sc_in<std::uint16_t> irq_fast_response{"irq_fast_response"};

  RvxCoreCycle<>* dut = nullptr;
  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(RvxCycleDriver);
  RvxCycleDriver(sc_core::sc_module_name name, RvxCoreCycle<>* core,
                 std::string stim, std::string out)
      : sc_core::sc_module(name), dut(core), stim_path(std::move(stim)),
        out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  enum Phase { kReset0, kPrograms, kReset1, kFreeRun, kDone };

  std::vector<Stim> stim;
  std::vector<Obs> obs;
  std::array<Capture, kCheckpointCount> captures{};
  bool interrupt_taken = false;
  std::uint32_t interrupt_mepc = 0;
  bool halt_pc_stable = true;
  std::uint32_t halt_pc = 0;
  bool halt_seen = false;

  void expect(bool condition, const std::string& message) {
    if (!condition) {
      ++failures;
      std::cout << "[sc] FAIL: " << message << "\n";
    }
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    halt.write(s.halt);
    irq_external.write(s.irq_external);
    irq_timer.write(s.irq_timer);
    irq_software.write(s.irq_software);
    irq_fast.write(s.irq_fast);
    real_time_clock.write(s.rtc);
  }

  Obs sample() {
    Obs o{};
    o[0] = rw_address.read();
    o[1] = read_request.read() ? 1u : 0u;
    o[2] = read_data.read();
    o[3] = read_response.read() ? 1u : 0u;
    o[4] = write_data.read();
    o[5] = write_strobe.read();
    o[6] = write_request.read() ? 1u : 0u;
    o[7] = write_response.read() ? 1u : 0u;
    o[8] = dut->pc();
    for (int i = 1; i <= 31; ++i) {
      o[static_cast<std::size_t>(8 + i)] = dut->x(i);
    }
    o[40] = dut->mstatus();
    o[41] = dut->mie();
    o[42] = dut->mtvec();
    o[43] = dut->mepc();
    o[44] = dut->mcause();
    o[45] = dut->mtval();
    o[46] = dut->mscratch();
    o[47] = irq_external_response.read() ? 1u : 0u;
    o[48] = irq_timer_response.read() ? 1u : 0u;
    o[49] = irq_software_response.read() ? 1u : 0u;
    o[50] = irq_fast_response.read();
    return o;
  }

  void capture(int index) {
    Capture& c = captures[static_cast<std::size_t>(index)];
    c.taken = true;
    c.snap.pc = dut->pc();
    for (int i = 0; i < 32; ++i) {
      c.snap.x[static_cast<std::size_t>(i)] = dut->x(i);
    }
    c.snap.mstatus = dut->mstatus();
    c.snap.mie = dut->mie();
    c.snap.mtvec = dut->mtvec();
    c.snap.mepc = dut->mepc();
    c.snap.mcause = dut->mcause();
    c.snap.mtval = dut->mtval();
    c.snap.mscratch = dut->mscratch();
    c.ram.assign(dut->bus.ram.begin(), dut->bus.ram.end());
  }

  void run() {
    dut->bus.reset_memory();
    dut->bus.load_image();

    Stim s0;
    s0.reset = true;
    s0.rtc = Params::kRtcBase;
    drive(s0);
    stim.push_back(s0);

    Phase phase = kReset0;
    int reset_count = 0;
    int free_count = 0;
    bool acked = false;
    int n = 0;

    while (phase != kDone && n < 20000) {
      wait(clock.negedge_event());

      const Obs o = sample();
      obs.push_back(o);

      if (phase == kPrograms) {
        for (int k = 0; k < kCheckpointCount; ++k) {
          if (!captures[static_cast<std::size_t>(k)].taken &&
              o[8] == kCheckpoints[k]) {
            capture(k);
          }
        }
      }
      if (phase == kFreeRun && stim[static_cast<std::size_t>(n)].halt) {
        if (!halt_seen) {
          halt_seen = true;
          halt_pc = o[8];
        } else if (o[8] != halt_pc) {
          halt_pc_stable = false;
        }
      }
      if ((o[44] & 0x80000000u) != 0 && !interrupt_taken) {
        interrupt_taken = true;
        interrupt_mepc = o[43];
      }
      if ((o[44] & 0x80000000u) != 0) {
        acked = true;
      }

      // Next cycle's stimulus.  It has to be resolved before the memory edge:
      // the edge models the *next* posedge, so it latches the reset level that
      // is about to be driven, not the one that was driven last cycle.
      Stim s;
      s.rtc = Params::kRtcBase + Params::kRtcStep * static_cast<std::uint64_t>(n + 1);
      switch (phase) {
        case kReset0:
          if (n + 1 >= Params::kResetCycles) {
            phase = kPrograms;
          } else {
            s.reset = true;
          }
          break;
        case kPrograms:
          s.irq_external = irq_policy(o[8], acked);
          if (o[8] == kCheckpoints[kCheckpointCount - 1]) {
            phase = kReset1;
            reset_count = 0;
          }
          break;
        case kReset1:
          s.reset = true;
          if (++reset_count >= Params::kResetCycles) {
            phase = kFreeRun;
            free_count = 0;
          }
          break;
        case kFreeRun:
          s.halt = free_count >= 2 && free_count < 2 + Params::kHaltCycles;
          if (++free_count >= Params::kFreeRunCycles) {
            phase = kDone;
          }
          break;
        default:
          break;
      }
      stim.push_back(s);
      drive(s);
      ++n;
    }

    // The last stimulus entry was driven for a cycle that was never observed;
    // stim.txt must describe exactly the cycles sc_out.txt does.
    stim.pop_back();

    dump();
    check_expectations();
    run_arch();

    std::cout << "[sc] rvx_core M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# image " << cbb_sc::rvx_core::kImageWords << "\n";
    for (int i = 0; i < cbb_sc::rvx_core::kImageWords; ++i) {
      char line[48];
      std::snprintf(line, sizeof(line), "%08x %08x\n",
                    cbb_sc::rvx_core::kProgramImage[i].addr,
                    cbb_sc::rvx_core::kProgramImage[i].data);
      sf << line;
    }
    sf << "# cycles " << stim.size() << "\n";
    for (const Stim& s : stim) {
      char line[96];
      std::snprintf(line, sizeof(line), "%d %d %d %d %d %04x %016llx\n",
                    s.reset ? 1 : 0, s.halt ? 1 : 0, s.irq_external ? 1 : 0,
                    s.irq_timer ? 1 : 0, s.irq_software ? 1 : 0,
                    static_cast<unsigned>(s.irq_fast),
                    static_cast<unsigned long long>(s.rtc));
      sf << line;
    }

    std::ofstream of(out_path);
    of << "# cycles " << obs.size() << "\n";
    for (const Obs& o : obs) {
      for (int i = 0; i < kObservedFields; ++i) {
        char field[16];
        std::snprintf(field, sizeof(field), "%08x", o[static_cast<std::size_t>(i)]);
        of << field << (i + 1 == kObservedFields ? '\n' : ' ');
      }
    }
  }

  void check_expectations() {
    for (int k = 0; k < kCheckpointCount; ++k) {
      expect(captures[static_cast<std::size_t>(k)].taken,
             "checkpoint 0x" + hex(kCheckpoints[k]) + " was never reached");
    }
    expect(interrupt_taken, "the external interrupt was never taken");
    if (interrupt_taken) {
      expect(interrupt_mepc == cbb_sc::rvx_core::kIrqMepcExpected,
             "interrupt mepc is 0x" + hex(interrupt_mepc) + ", expected 0x" +
                 hex(cbb_sc::rvx_core::kIrqMepcExpected));
    }
    expect(halt_seen, "the halt window never overlapped the run");
    expect(halt_pc_stable, "halt did not freeze the program counter");
  }

  static std::string hex(std::uint32_t value) {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%08x", value);
    return buffer;
  }

  // M_A: one instruction per transaction, no bus, no clock.
  void run_arch() {
    RvxCoreArch<> arch;
    arch.reset();
    const int before = failures;
    bool acked = false;
    int ck = 0;
    int guard = 0;
    while (ck < kCheckpointCount && guard++ < 100000) {
      ArchInputs in;
      in.irq_external = irq_policy(arch.pc, acked);
      arch.step(in);
      if ((arch.mcause & 0x80000000u) != 0) {
        acked = true;
      }
      if (arch.pc == kCheckpoints[ck]) {
        compare(ck, arch);
        ++ck;
      }
    }
    if (ck < kCheckpointCount) {
      expect(false, "M_A did not reach every checkpoint");
    }
    arch_failures_ = failures - before;
    std::cout << "[sc] rvx_core M_A: " << arch_failures_ << " failure(s)\n";
  }

  void compare(int index, const RvxCoreArch<>& arch) {
    const Capture& c = captures[static_cast<std::size_t>(index)];
    const std::string tag = "checkpoint 0x" + hex(kCheckpoints[index]);
    const RvxSnapshot& a = arch.snapshot();
    if (!c.taken) {
      expect(false, tag + ": M_P never reached it");
      return;
    }
    if (a.pc != c.snap.pc) {
      expect(false, tag + ": pc m_p=0x" + hex(c.snap.pc) + " m_a=0x" + hex(a.pc));
    }
    for (int i = 1; i < 32; ++i) {
      if (a.x[static_cast<std::size_t>(i)] != c.snap.x[static_cast<std::size_t>(i)]) {
        expect(false, tag + ": x" + std::to_string(i) + " m_p=0x" +
                          hex(c.snap.x[static_cast<std::size_t>(i)]) + " m_a=0x" +
                          hex(a.x[static_cast<std::size_t>(i)]));
      }
    }
    if (a.mstatus != c.snap.mstatus) {
      expect(false, tag + ": mstatus m_p=0x" + hex(c.snap.mstatus) + " m_a=0x" + hex(a.mstatus));
    }
    if (a.mie != c.snap.mie) {
      expect(false, tag + ": mie m_p=0x" + hex(c.snap.mie) + " m_a=0x" + hex(a.mie));
    }
    if (a.mtvec != c.snap.mtvec) {
      expect(false, tag + ": mtvec m_p=0x" + hex(c.snap.mtvec) + " m_a=0x" + hex(a.mtvec));
    }
    if (a.mepc != c.snap.mepc) {
      expect(false, tag + ": mepc m_p=0x" + hex(c.snap.mepc) + " m_a=0x" + hex(a.mepc));
    }
    if (a.mcause != c.snap.mcause) {
      expect(false, tag + ": mcause m_p=0x" + hex(c.snap.mcause) + " m_a=0x" + hex(a.mcause));
    }
    if (a.mtval != c.snap.mtval) {
      expect(false, tag + ": mtval m_p=0x" + hex(c.snap.mtval) + " m_a=0x" + hex(a.mtval));
    }
    if (a.mscratch != c.snap.mscratch) {
      expect(false, tag + ": mscratch m_p=0x" + hex(c.snap.mscratch) + " m_a=0x" +
                        hex(a.mscratch));
    }
    for (int i = 0; i < Params::kMemoryWords; ++i) {
      if (arch.mem.ram[static_cast<std::size_t>(i)] != c.ram[static_cast<std::size_t>(i)]) {
        expect(false, tag + ": memory word " + hex(static_cast<std::uint32_t>(i) * 4) +
                          " m_p=0x" + hex(c.ram[static_cast<std::size_t>(i)]) +
                          " m_a=0x" + hex(arch.mem.ram[static_cast<std::size_t>(i)]));
      }
    }
  }

  int arch_failures_ = 0;
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<bool> reset;
  sc_core::sc_signal<bool> halt;
  sc_core::sc_signal<bool> irq_external;
  sc_core::sc_signal<bool> irq_timer;
  sc_core::sc_signal<bool> irq_software;
  sc_core::sc_signal<std::uint16_t> irq_fast;
  sc_core::sc_signal<std::uint64_t> real_time_clock;
  sc_core::sc_signal<std::uint32_t> rw_address;
  sc_core::sc_signal<std::uint32_t> read_data;
  sc_core::sc_signal<bool> read_request;
  sc_core::sc_signal<bool> read_response;
  sc_core::sc_signal<std::uint32_t> write_data;
  sc_core::sc_signal<std::uint8_t> write_strobe;
  sc_core::sc_signal<bool> write_request;
  sc_core::sc_signal<bool> write_response;
  sc_core::sc_signal<bool> irq_external_response;
  sc_core::sc_signal<bool> irq_timer_response;
  sc_core::sc_signal<bool> irq_software_response;
  sc_core::sc_signal<std::uint16_t> irq_fast_response;

  ScClock clock("clock");
  RvxCoreCycle<> dut("dut");
  RvxCycleDriver driver("driver", &dut, stim_path, out_path);

  clock.clk(clk);
  dut.clock(clk);
  dut.reset(reset);
  dut.halt(halt);
  dut.rw_address(rw_address);
  dut.read_data(read_data);
  dut.read_request(read_request);
  dut.read_response(read_response);
  dut.write_data(write_data);
  dut.write_strobe(write_strobe);
  dut.write_request(write_request);
  dut.write_response(write_response);
  dut.irq_external(irq_external);
  dut.irq_external_response(irq_external_response);
  dut.irq_timer(irq_timer);
  dut.irq_timer_response(irq_timer_response);
  dut.irq_software(irq_software);
  dut.irq_software_response(irq_software_response);
  dut.irq_fast(irq_fast);
  dut.irq_fast_response(irq_fast_response);
  dut.real_time_clock(real_time_clock);

  driver.clock(clk);
  driver.reset(reset);
  driver.halt(halt);
  driver.rw_address(rw_address);
  driver.read_data(read_data);
  driver.read_request(read_request);
  driver.read_response(read_response);
  driver.write_data(write_data);
  driver.write_strobe(write_strobe);
  driver.write_request(write_request);
  driver.write_response(write_response);
  driver.irq_external(irq_external);
  driver.irq_external_response(irq_external_response);
  driver.irq_timer(irq_timer);
  driver.irq_timer_response(irq_timer_response);
  driver.irq_software(irq_software);
  driver.irq_software_response(irq_software_response);
  driver.irq_fast(irq_fast);
  driver.irq_fast_response(irq_fast_response);
  driver.real_time_clock(real_time_clock);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
