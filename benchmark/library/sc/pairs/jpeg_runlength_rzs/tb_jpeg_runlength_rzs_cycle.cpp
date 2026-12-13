// SPDX-License-Identifier: MIT
//
// Testbench for the jpeg_runlength_rzs companion pair.
//
//   1. drives a symbol stream (valid AC, ZRL, EOB, DC, negative amplitudes,
//      den=0 bubbles, frozen enable) into the M_P companion, writing
//      build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract step view cycle by cycle, and that
//      ZRL and EOB stay distinct;
//   3. exercises the M_A wrapper end to end.
//
// Cycle convention (shared with tb_jpeg_runlength_rzs_cosim.sv): inputs are
// driven at a clk negedge, registers commit at the next posedge, outputs are
// recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "jpeg_runlength_rzs_arch.h"
#include "jpeg_runlength_rzs_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::jpeg_runlength_rzs::JpegRunlengthRzsArch;
using cbb_sc::jpeg_runlength_rzs::JpegRunlengthRzsCycle;
using cbb_sc::jpeg_runlength_rzs::Params;
using cbb_sc::jpeg_runlength_rzs::RzsContractView;
using cbb_sc::jpeg_runlength_rzs::RzsSymbol;

namespace {

constexpr int kResetCycles = 3;
constexpr int kMidReset = 2;
constexpr int kDrain = 2;

struct Stim {
  bool reset = false;
  bool enable = true;
  RzsSymbol sym;
};

std::vector<Stim> build_stimulus(int& n_cycles) {
  std::vector<Stim> stim;
  auto push = [&stim](bool enable, std::uint64_t rlen, std::uint64_t size,
                      std::uint64_t amp, bool den, bool dc) {
    Stim s;
    s.enable = enable;
    s.sym.rlen = rlen;
    s.sym.size = size;
    s.sym.amp = amp;
    s.sym.den = den;
    s.sym.dc = dc;
    stim.push_back(s);
  };
  // DC coefficient, then valid AC, ZRL, EOB and a negative amplitude.
  push(true, 0, 5, 0x00A, true, true);
  push(true, 3, 5, 0x00A, true, false);
  push(true, 15, 0, 0x000, true, false);   // ZRL
  push(true, 0, 0, 0x000, true, false);    // EOB
  push(true, 2, 12, 0x800, true, false);   // amp = -2048
  push(true, 1, 1, 0xFFF, true, false);    // amp = -1
  push(true, 7, 4, 0x123, true, false);
  push(false, 9, 9, 0x456, true, false);   // frozen: enable low
  push(false, 9, 9, 0x456, true, false);
  push(true, 0, 0, 0x000, false, false);   // bubble
  push(true, 4, 6, 0x0AB, true, false);
  push(true, 0, 0, 0x000, true, false);    // EOB again
  push(true, 15, 0, 0x000, true, false);   // ZRL again
  for (int i = 0; i < 16; ++i) {
    push(true, static_cast<std::uint64_t>(i & 0xF),
         static_cast<std::uint64_t>((i * 3) & 0xF),
         static_cast<std::uint64_t>(i * 7) & Params::kCoeffMask, (i % 3) != 0,
         (i % 5) == 0);
  }

  std::vector<Stim> full(static_cast<std::size_t>(kResetCycles));
  for (int i = 0; i < kResetCycles; ++i) full[static_cast<std::size_t>(i)].reset = true;
  for (const Stim& s : stim) full.push_back(s);
  for (int i = 0; i < kMidReset; ++i) {
    Stim s;
    s.reset = true;
    full.push_back(s);
  }
  for (int i = 0; i < kDrain; ++i) full.push_back(Stim{});
  n_cycles = static_cast<int>(full.size());
  return full;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<bool> enable{"enable"};
  sc_core::sc_out<std::uint64_t> rlen{"rlen"};
  sc_core::sc_out<std::uint64_t> size{"size"};
  sc_core::sc_out<std::uint64_t> amp{"amp"};
  sc_core::sc_out<bool> den{"den"};
  sc_core::sc_out<bool> dc{"dc"};
  sc_core::sc_in<std::uint64_t> rlen_out{"rlen_out"};
  sc_core::sc_in<std::uint64_t> size_out{"size_out"};
  sc_core::sc_in<std::uint64_t> amp_out{"amp_out"};
  sc_core::sc_in<bool> den_out{"den_out"};
  sc_core::sc_in<bool> dc_out{"dc_out"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;
  int n_cycles = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void run() {
    stim_ = build_stimulus(n_cycles);
    expected_.assign(stim_.size(), RzsSymbol{});
    outs_.assign(stim_.size(), RzsSymbol{});

    typename RzsContractView<>::StepView view;
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      expected_[n] = view.step(stim_[n].reset, stim_[n].enable, stim_[n].sym);
    }

    drive(stim_[0]);
    for (std::size_t n = 1; n < stim_.size(); ++n) {
      wait(clk.negedge_event());
      record(n - 1);
      drive(stim_[n]);
    }
    wait(clk.negedge_event());
    record(stim_.size() - 1);

    dump();
    check_contract_view();
    std::cout << "[sc] jpeg_runlength_rzs M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    enable.write(s.enable);
    rlen.write(s.sym.rlen);
    size.write(s.sym.size);
    amp.write(s.sym.amp);
    den.write(s.sym.den);
    dc.write(s.sym.dc);
  }

  void record(std::size_t index) {
    RzsSymbol& o = outs_[index];
    o.rlen = rlen_out.read();
    o.size = size_out.read();
    o.amp = amp_out.read();
    o.den = den_out.read();
    o.dc = dc_out.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << n_cycles << " coeff_width=" << Params::kCoeffWidth << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %x %x %03llx %d %d\n",
                    s.reset ? 1 : 0, s.enable ? 1 : 0,
                    static_cast<unsigned>(s.sym.rlen),
                    static_cast<unsigned>(s.sym.size),
                    static_cast<unsigned long long>(s.sym.amp), s.sym.den ? 1 : 0,
                    s.sym.dc ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << n_cycles << "\n";
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const RzsSymbol& o = outs_[n];
      char line[64];
      std::snprintf(line, sizeof(line), "%x %x %03llx %d %d\n",
                    static_cast<unsigned>(o.rlen), static_cast<unsigned>(o.size),
                    static_cast<unsigned long long>(o.amp), o.den ? 1 : 0,
                    o.dc ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const RzsSymbol& e = expected_[n];
      const RzsSymbol& g = outs_[n];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.rlen == e.rlen, "M_A/M_P rlen mismatch" + tag);
      expect(g.size == e.size, "M_A/M_P size mismatch" + tag);
      expect(g.amp == e.amp, "M_A/M_P amp mismatch" + tag);
      expect(g.den == e.den, "M_A/M_P den mismatch" + tag);
      expect(g.dc == e.dc, "M_A/M_P dc mismatch" + tag);
    }
    // ZRL and EOB must stay distinct: a ZRL (15,0,1) never becomes an EOB.
    bool saw_zrl = false, saw_eob = false;
    for (const RzsSymbol& o : outs_) {
      if (o.den && o.rlen == Params::kZrlRun && o.size == 0) saw_zrl = true;
      if (o.den && o.rlen == Params::kEobRun && o.size == 0) saw_eob = true;
    }
    expect(saw_zrl, "ZRL symbol never appeared at the output");
    expect(saw_eob, "EOB symbol never appeared at the output");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<RzsSymbol> expected_;
  std::vector<RzsSymbol> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<RzsSymbol> req{"req"};
  sc_core::sc_fifo_in<RzsSymbol> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (int i = 0; i < 16; ++i) {
      RzsSymbol symbol;
      symbol.rlen = static_cast<std::uint64_t>(i & 0xF);
      symbol.size = static_cast<std::uint64_t>((i * 3) & 0xF);
      symbol.amp = static_cast<std::uint64_t>(i * 37) & Params::kCoeffMask;
      symbol.den = (i % 3) != 0;
      symbol.dc = (i % 4) == 0;
      req.write(symbol);
      const RzsSymbol got = rsp.read();
      if (got.rlen != symbol.rlen || got.size != symbol.size ||
          got.amp != symbol.amp || got.den != symbol.den || got.dc != symbol.dc) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] jpeg_runlength_rzs M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> enable{"enable"};
  sc_core::sc_signal<std::uint64_t> rlen{"rlen"};
  sc_core::sc_signal<std::uint64_t> size{"size"};
  sc_core::sc_signal<std::uint64_t> amp{"amp"};
  sc_core::sc_signal<bool> den{"den"};
  sc_core::sc_signal<bool> dc{"dc"};
  sc_core::sc_signal<std::uint64_t> rlen_out{"rlen_out"};
  sc_core::sc_signal<std::uint64_t> size_out{"size_out"};
  sc_core::sc_signal<std::uint64_t> amp_out{"amp_out"};
  sc_core::sc_signal<bool> den_out{"den_out"};
  sc_core::sc_signal<bool> dc_out{"dc_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  JpegRunlengthRzsCycle<> dut{"dut"};
  dut.clk_in(clk);
  dut.reset_in(reset);
  dut.enable_in(enable);
  dut.rlen_in(rlen);
  dut.size_in(size);
  dut.amp_in(amp);
  dut.den_in(den);
  dut.dc_in(dc);
  dut.rlen_out(rlen_out);
  dut.size_out(size_out);
  dut.amp_out(amp_out);
  dut.den_out(den_out);
  dut.dc_out(dc_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.enable(enable);
  driver.rlen(rlen);
  driver.size(size);
  driver.amp(amp);
  driver.den(den);
  driver.dc(dc);
  driver.rlen_out(rlen_out);
  driver.size_out(size_out);
  driver.amp_out(amp_out);
  driver.den_out(den_out);
  driver.dc_out(dc_out);

  sc_core::sc_fifo<RzsSymbol> arch_req{"arch_req", 4};
  sc_core::sc_fifo<RzsSymbol> arch_rsp{"arch_rsp", 4};
  JpegRunlengthRzsArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] JPEG_RUNLENGTH_RZS PAIR PASS\n"
                              : "[sc] JPEG_RUNLENGTH_RZS PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
