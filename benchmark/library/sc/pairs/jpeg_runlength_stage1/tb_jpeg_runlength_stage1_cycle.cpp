// SPDX-License-Identifier: MIT
//
// Testbench for the jpeg_runlength_stage1 companion pair.
//
//   1. drives three coefficient blocks (sparse zeros, a sixteen-zero run, a
//      full-scale negative coefficient, a frozen enable) into the M_P
//      companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract step view cycle by cycle;
//   3. checks the contract's symbol bookkeeping (DC, ZRL, EOB) and exercises
//      the M_A wrapper.
//
// Cycle convention (shared with tb_jpeg_runlength_stage1_cosim.sv): inputs are
// driven at a clk negedge, registers commit at the next posedge, outputs are
// recorded at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "jpeg_runlength_stage1_arch.h"
#include "jpeg_runlength_stage1_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::jpeg_runlength_stage1::JpegRunlengthStage1Arch;
using cbb_sc::jpeg_runlength_stage1::JpegRunlengthStage1Cycle;
using cbb_sc::jpeg_runlength_stage1::Params;
using cbb_sc::jpeg_runlength_stage1::Stage1ContractView;
using cbb_sc::jpeg_runlength_stage1::Stage1Request;
using cbb_sc::jpeg_runlength_stage1::Stage1Response;

namespace {

constexpr int kResetCycles = 3;
constexpr int kMidReset = 2;
constexpr int kDrain = 2;
constexpr int kBlockCoeffs = 64;

struct Stim {
  bool reset = false;
  bool enable = true;
  bool go = false;
  std::uint64_t din = 0;
};

std::vector<Stim> build_stimulus(int& n_cycles) {
  std::vector<Stim> stim;
  struct Block {
    std::uint64_t dc;
    int kind;  // 0 sparse, 1 sixteen zeros then -2048, 2 dense
    int freeze_from;
  };
  const Block blocks[] = {{5, 0, -1}, {0xFFD, 1, -1}, {1, 2, 20}};
  for (const Block& blk : blocks) {
    Stim go;
    go.go = true;
    go.din = blk.dc;
    stim.push_back(go);
    for (int i = 0; i < kBlockCoeffs; ++i) {
      Stim s;
      if (blk.freeze_from >= 0 && i >= blk.freeze_from && i < blk.freeze_from + 5) {
        s.enable = false;
      }
      if (blk.kind == 0) {
        s.din = (i == 2) ? 7 : 0;
      } else if (blk.kind == 1) {
        s.din = (i == 16) ? 0x800 : 0;
      } else {
        s.din = (i % 3 == 0) ? 0 : (static_cast<std::uint64_t>(i + 1) & Params::kCoeffMask);
      }
      stim.push_back(s);
    }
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
  sc_core::sc_out<bool> go{"go"};
  sc_core::sc_out<std::uint64_t> din{"din"};
  sc_core::sc_in<std::uint64_t> rlen_out{"rlen_out"};
  sc_core::sc_in<std::uint64_t> size_out{"size_out"};
  sc_core::sc_in<std::uint64_t> amp_out{"amp_out"};
  sc_core::sc_in<bool> den_out{"den_out"};
  sc_core::sc_in<bool> dcterm_out{"dcterm_out"};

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
    expected_.assign(stim_.size(), Stage1Response{});
    outs_.assign(stim_.size(), Stage1Response{});

    typename Stage1ContractView<>::StepView view;
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      expected_[n] = view.step(stim_[n].reset, stim_[n].enable, stim_[n].go,
                               stim_[n].din);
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
    check_symbol_bookkeeping();
    std::cout << "[sc] jpeg_runlength_stage1 M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    enable.write(s.enable);
    go.write(s.go);
    din.write(s.din);
  }

  void record(std::size_t index) {
    Stage1Response& o = outs_[index];
    o.rlen = rlen_out.read();
    o.size = size_out.read();
    o.amp = amp_out.read();
    o.den = den_out.read();
    o.dcterm = dcterm_out.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << n_cycles << " coeff_width=" << Params::kCoeffWidth
       << " block_coefficients=" << kBlockCoeffs << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %03llx\n", s.reset ? 1 : 0,
                    s.enable ? 1 : 0, s.go ? 1 : 0,
                    static_cast<unsigned long long>(s.din));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << n_cycles << "\n";
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const Stage1Response& o = outs_[n];
      char line[64];
      std::snprintf(line, sizeof(line), "%x %x %03llx %d %d\n",
                    static_cast<unsigned>(o.rlen), static_cast<unsigned>(o.size),
                    static_cast<unsigned long long>(o.amp), o.den ? 1 : 0,
                    o.dcterm ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      const Stage1Response& e = expected_[n];
      const Stage1Response& g = outs_[n];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.rlen == e.rlen, "M_A/M_P rlen mismatch" + tag);
      expect(g.size == e.size, "M_A/M_P size mismatch" + tag);
      expect(g.amp == e.amp, "M_A/M_P amp mismatch" + tag);
      expect(g.den == e.den, "M_A/M_P den mismatch" + tag);
      expect(g.dcterm == e.dcterm, "M_A/M_P dcterm mismatch" + tag);
    }
  }

  // Contract-level bookkeeping over the three blocks.
  void check_symbol_bookkeeping() {
    int dc_symbols = 0, zrl_symbols = 0, eob_symbols = 0, valid = 0;
    for (const Stage1Response& o : outs_) {
      if (!o.den) continue;
      ++valid;
      if (o.dcterm) ++dc_symbols;
      if (!o.dcterm && o.rlen == Params::kZrlZeroRun && o.size == 0) ++zrl_symbols;
      if (!o.dcterm && o.rlen == 0 && o.size == 0) ++eob_symbols;
    }
    expect(dc_symbols == 3, "expected 3 DC symbols, got " + std::to_string(dc_symbols));
    // Independent recount of the stimulus (sixteen-zero runs across the three
    // blocks): block A emits 4, block B 2, block C 0.
    expect(zrl_symbols == 6, "expected 6 ZRL symbols, got " + std::to_string(zrl_symbols));
    expect(eob_symbols == 2, "expected 2 EOB symbols, got " + std::to_string(eob_symbols));
    expect(valid > 3, "expected the stage to emit data symbols");
    // A full-scale negative coefficient must encode as size 12.
    bool saw_size12 = false;
    for (const Stage1Response& o : outs_) {
      if (o.den && o.size == 12 && o.amp == 0x800) saw_size12 = true;
    }
    expect(saw_size12, "coefficient -2048 was not encoded with size 12");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<Stage1Response> expected_;
  std::vector<Stage1Response> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<Stage1Request> req{"req"};
  sc_core::sc_fifo_in<Stage1Response> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    typename Stage1ContractView<>::StepView view;
    for (int i = 0; i < 70; ++i) {
      Stage1Request request;
      request.go = (i == 0);
      request.din = (i % 4 == 0) ? 0 : (static_cast<std::uint64_t>(i) & Params::kCoeffMask);
      req.write(request);
      const Stage1Response got = rsp.read();
      const Stage1Response expected = view.step(false, true, request.go, request.din);
      if (got.rlen != expected.rlen || got.size != expected.size ||
          got.amp != expected.amp || got.den != expected.den ||
          got.dcterm != expected.dcterm) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] jpeg_runlength_stage1 M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> enable{"enable"};
  sc_core::sc_signal<bool> go{"go"};
  sc_core::sc_signal<std::uint64_t> din{"din"};
  sc_core::sc_signal<std::uint64_t> rlen_out{"rlen_out"};
  sc_core::sc_signal<std::uint64_t> size_out{"size_out"};
  sc_core::sc_signal<std::uint64_t> amp_out{"amp_out"};
  sc_core::sc_signal<bool> den_out{"den_out"};
  sc_core::sc_signal<bool> dcterm_out{"dcterm_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  JpegRunlengthStage1Cycle<> dut{"dut"};
  dut.clk_in(clk);
  dut.reset_in(reset);
  dut.enable_in(enable);
  dut.go_in(go);
  dut.din_in(din);
  dut.rlen_out(rlen_out);
  dut.size_out(size_out);
  dut.amp_out(amp_out);
  dut.den_out(den_out);
  dut.dcterm_out(dcterm_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.enable(enable);
  driver.go(go);
  driver.din(din);
  driver.rlen_out(rlen_out);
  driver.size_out(size_out);
  driver.amp_out(amp_out);
  driver.den_out(den_out);
  driver.dcterm_out(dcterm_out);

  sc_core::sc_fifo<Stage1Request> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Stage1Response> arch_rsp{"arch_rsp", 4};
  JpegRunlengthStage1Arch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] JPEG_RUNLENGTH_STAGE1 PAIR PASS\n"
                              : "[sc] JPEG_RUNLENGTH_STAGE1 PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
