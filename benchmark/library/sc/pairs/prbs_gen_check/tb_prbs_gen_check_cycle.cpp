// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the prbs_gen_check companion pair.
//   1. drives both M_P instances (CHECK_MODE=0 and CHECK_MODE=1) and dumps
//      build/stim.txt + build/sc_out.txt;
//   2. checks each M_P against its M_A contract view on the same vectors;
//   3. re-checks the contract property with an independent PRBS reference: the
//      generator word is the feedback sequence, and the checker reports
//      feedback xor data_in (zero for a clean stream, 1 per corrupted bit).
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "prbs_gen_check_arch.h"
#include "prbs_gen_check_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::prbs_gen_check::ParamsT;
using cbb_sc::prbs_gen_check::PrbsContractView;
using cbb_sc::prbs_gen_check::PrbsGenCheckArch;
using cbb_sc::prbs_gen_check::PrbsGenCheckCycle;
using cbb_sc::prbs_gen_check::PrbsRequest;
using cbb_sc::prbs_gen_check::PrbsResponse;

namespace {

constexpr int kPolyLength = 31;
constexpr int kPolyTap = 3;
constexpr int kWidth = 16;
constexpr int kResetCycles = 3;
constexpr int kRunCycles = 60;
constexpr int kResetPulse = 2;
constexpr int kDrain = 3;
constexpr int kNumCycles = kResetCycles + kRunCycles + kResetPulse + kDrain;

struct Stim {
  bool rst = false;
  std::uint64_t data_in = 0;
};

// Independent PRBS reference (not the contract view).
struct PrbsRef {
  std::uint64_t state = (1ull << kPolyLength) - 1;

  std::uint64_t step(std::uint64_t data_in, int mode) {
    std::uint64_t work = state;
    std::uint64_t out = 0;
    for (int i = 0; i < kWidth; ++i) {
      const std::uint64_t fb = ((work >> (kPolyLength - kPolyTap)) ^ work) & 1u;
      const std::uint64_t in_bit = (data_in >> i) & 1u;
      out |= (fb ^ in_bit) << i;
      const std::uint64_t shifted = (mode == 0) ? fb : in_bit;
      work = (work >> 1) | (shifted << (kPolyLength - 1));
    }
    state = work;
    return out;
  }
};

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst = true;
  }
  PrbsRef gen_ref;
  for (int n = kResetCycles; n < kResetCycles + kRunCycles; ++n) {
    const int i = n - kResetCycles;
    const std::uint64_t clean = gen_ref.step(0, 0);  // the generator's word
    Stim s;
    if (i < 4) {
      s.data_in = 0;                       // generator must be fed zeros
    } else if (i % 6 == 5) {
      s.data_in = clean ^ 0x0024ull;       // corrupted: checker must flag
    } else {
      s.data_in = clean;                   // clean stream: checker reports 0
    }
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + i)].rst = true;
  }
  for (int i = 0; i < kDrain; ++i) {
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + kResetPulse + i)].data_in = 0;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<std::uint64_t> data_in{"data_in"};
  sc_core::sc_in<std::uint64_t> gen_out{"gen_out"};
  sc_core::sc_in<std::uint64_t> chk_out{"chk_out"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void run() {
    const std::vector<Stim> stim = build_stimulus();
    gens.assign(static_cast<std::size_t>(kNumCycles), 0);
    chks.assign(static_cast<std::size_t>(kNumCycles), 0);
    rst.write(stim[0].rst);
    data_in.write(stim[0].data_in);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        gens[static_cast<std::size_t>(n - 1)] = gen_out.read();
        chks[static_cast<std::size_t>(n - 1)] = chk_out.read();
      }
      rst.write(stim[static_cast<std::size_t>(n)].rst);
      data_in.write(stim[static_cast<std::size_t>(n)].data_in);
    }
    wait(clk.negedge_event());
    gens[static_cast<std::size_t>(kNumCycles - 1)] = gen_out.read();
    chks[static_cast<std::size_t>(kNumCycles - 1)] = chk_out.read();

    dump(stim);
    check_contract_view(stim);
    check_reference(stim);

    std::cout << "[sc] prbs_gen_check M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " check_mode=0/1 poly_length=" << kPolyLength
       << " poly_tap=" << kPolyTap << " width=" << kWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %04llx\n", s.rst ? 1 : 0,
                    static_cast<unsigned long long>(s.data_in));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%04llx %04llx\n",
                    static_cast<unsigned long long>(gens[static_cast<std::size_t>(n)]),
                    static_cast<unsigned long long>(chks[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    PrbsContractView<ParamsT<0>> gen_view;
    PrbsContractView<ParamsT<1>> chk_view;
    for (int n = 0; n < kNumCycles; ++n) {
      PrbsRequest request;
      request.rst = stim[static_cast<std::size_t>(n)].rst;
      request.data_in = stim[static_cast<std::size_t>(n)].data_in;
      const PrbsResponse gen = gen_view.apply(request);
      const PrbsResponse chk = chk_view.apply(request);
      expect(gens[static_cast<std::size_t>(n)] == gen.data_out,
             "M_A/M_P generator mismatch at cycle " + std::to_string(n));
      expect(chks[static_cast<std::size_t>(n)] == chk.data_out,
             "M_A/M_P checker mismatch at cycle " + std::to_string(n));
    }
  }

  void check_reference(const std::vector<Stim>& stim) {
    PrbsRef gen_ref;
    PrbsRef chk_ref;
    int corrupted = 0;
    int clean = 0;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      std::uint64_t gen_expected;
      std::uint64_t chk_expected;
      if (s.rst) {
        gen_ref.state = (1ull << kPolyLength) - 1;
        chk_ref.state = (1ull << kPolyLength) - 1;
        gen_expected = 0xFFFFu;
        chk_expected = 0xFFFFu;
      } else {
        gen_expected = gen_ref.step(s.data_in, 0);
        chk_expected = chk_ref.step(s.data_in, 1);
        if (chk_expected != 0) {
          ++corrupted;
        } else {
          ++clean;
        }
      }
      expect(gens[static_cast<std::size_t>(n)] == gen_expected,
             "generator reference mismatch at cycle " + std::to_string(n));
      expect(chks[static_cast<std::size_t>(n)] == chk_expected,
             "checker reference mismatch at cycle " + std::to_string(n));
    }
    expect(corrupted > 0, "stimulus never corrupted the stream");
    expect(clean > 0, "stimulus never delivered a clean stream");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> gens;
  std::vector<std::uint64_t> chks;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<PrbsRequest> gen_req{"gen_req"};
  sc_core::sc_fifo_in<PrbsResponse> gen_rsp{"gen_rsp"};
  sc_core::sc_fifo_out<PrbsRequest> chk_req{"chk_req"};
  sc_core::sc_fifo_in<PrbsResponse> chk_rsp{"chk_rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    PrbsContractView<ParamsT<0>> gen_view;
    PrbsContractView<ParamsT<1>> chk_view;
    for (int i = 0; i < 24; ++i) {
      PrbsRequest request;
      request.data_in = (i < 2) ? 0 : static_cast<std::uint64_t>(0xA55A ^ (i * 7));
      gen_req.write(request);
      chk_req.write(request);
      const PrbsResponse gen = gen_rsp.read();
      const PrbsResponse chk = chk_rsp.read();
      if (gen.data_out != gen_view.apply(request).data_out ||
          chk.data_out != chk_view.apply(request).data_out) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] prbs_gen_check M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<std::uint64_t> data_in{"data_in"};
  sc_core::sc_signal<std::uint64_t> gen_out{"gen_out"};
  sc_core::sc_signal<std::uint64_t> chk_out{"chk_out"};

  ScClock clock{"clock"};
  clock.clk(clk);

  PrbsGenCheckCycle<ParamsT<0>> gen{"gen"};
  gen.clk(clk);
  gen.rst(rst);
  gen.data_in(data_in);
  gen.data_out(gen_out);

  PrbsGenCheckCycle<ParamsT<1>> chk{"chk"};
  chk.clk(clk);
  chk.rst(rst);
  chk.data_in(data_in);
  chk.data_out(chk_out);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.data_in(data_in);
  driver.gen_out(gen_out);
  driver.chk_out(chk_out);

  sc_core::sc_fifo<PrbsRequest> gen_req{"gen_req", 4};
  sc_core::sc_fifo<PrbsResponse> gen_rsp{"gen_rsp", 4};
  sc_core::sc_fifo<PrbsRequest> chk_req{"chk_req", 4};
  sc_core::sc_fifo<PrbsResponse> chk_rsp{"chk_rsp", 4};
  PrbsGenCheckArch<ParamsT<0>> gen_arch{"gen_arch"};
  gen_arch.req(gen_req);
  gen_arch.rsp(gen_rsp);
  PrbsGenCheckArch<ParamsT<1>> chk_arch{"chk_arch"};
  chk_arch.req(chk_req);
  chk_arch.rsp(chk_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.gen_req(gen_req);
  arch_check.gen_rsp(gen_rsp);
  arch_check.chk_req(chk_req);
  arch_check.chk_rsp(chk_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] PRBS_GEN_CHECK PAIR PASS\n"
                              : "[sc] PRBS_GEN_CHECK PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
