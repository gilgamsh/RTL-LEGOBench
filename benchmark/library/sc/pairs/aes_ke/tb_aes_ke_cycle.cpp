// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the aes_ke companion pair.
//
//   1. drives two key expansions (the FIPS-197 A.3 key, then a random one) and
//      dumps build/stim.txt + build/sc_out.txt for the RTL co-simulation;
//   2. checks M_P against M_A once the 14-step wavefront has settled;
//   3. checks M_A against the FIPS-197 A.3 round keys, so a pass is evidence
//      about AES-256 key expansion and not only about M_P matching M_A.
//
// Cycle convention as in every pair: inputs at a clk negedge, registers commit
// at the next posedge, outputs recorded at the following negedge.
#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "aes_common.h"
#include "aes_ke_arch.h"
#include "aes_ke_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::aes_ke::AesKeContractView;
using cbb_sc::aes_ke::AesKeCycle;
using cbb_sc::aes_ke::AesKeRequest;
using cbb_sc::aes::Key256;
using cbb_sc::aes_ke::ExpandedKey;
using cbb_sc::aes_ke::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kAfterStart = 20;   // idle cycles after each start pulse
constexpr int kResetPulse = 2;
constexpr int kTail = 2;
constexpr int kNumCycles =
    kResetCycles + 2 * (1 + kAfterStart) + kResetPulse + kTail;

// FIPS-197 Appendix A.3.
constexpr std::array<std::uint32_t, 8> kFipsKey = {
    0x603deb10, 0x15ca71be, 0x2b73aef0, 0x857d7781,
    0x1f352c07, 0x3b6108d7, 0x2d9810a3, 0x0914dff4};
constexpr std::array<std::uint32_t, 60> kFipsExpanded = {
    0x603deb10, 0x15ca71be, 0x2b73aef0, 0x857d7781, 0x1f352c07, 0x3b6108d7,
    0x2d9810a3, 0x0914dff4, 0x9ba35411, 0x8e6925af, 0xa51a8b5f, 0x2067fcde,
    0xa8b09c1a, 0x93d194cd, 0xbe49846e, 0xb75d5b9a, 0xd59aecb8, 0x5bf3c917,
    0xfee94248, 0xde8ebe96, 0xb5a9328a, 0x2678a647, 0x98312229, 0x2f6c79b3,
    0x812c81ad, 0xdadf48ba, 0x24360af2, 0xfab8b464, 0x98c5bfc9, 0xbebd198e,
    0x268c3ba7, 0x09e04214, 0x68007bac, 0xb2df3316, 0x96e939e4, 0x6c518d80,
    0xc814e204, 0x76a9fb8a, 0x5025c02d, 0x59c58239, 0xde136967, 0x6ccc5a71,
    0xfa256395, 0x9674ee15, 0x5886ca5d, 0x2e2f31d7, 0x7e0af1fa, 0x27cf73c3,
    0x749c47ab, 0x18501dda, 0xe2757e4f, 0x7401905a, 0xcafaaae3, 0xe4d59b34,
    0x9adf6ace, 0xbd10190d, 0xfe4890d1, 0xe6188d0b, 0x046df344, 0x706c631e};

struct Stim {
  bool rst_n = true;
  bool start = false;
  Key256 key;
};

std::uint64_t lcg(std::uint64_t& state) {
  state = state * 6364136223846793005ull + 1442695040888963407ull;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint64_t state = 0xA5C0FFEEull;

  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }

  int cycle = kResetCycles;
  for (int k = 0; k < 2; ++k) {
    Stim s;
    s.rst_n = true;
    s.start = true;
    if (k == 0) {
      s.key.word = kFipsKey;
    } else {
      for (int i = 0; i < 8; ++i) {
        s.key.word[static_cast<std::size_t>(i)] = static_cast<std::uint32_t>(lcg(state) >> 32);
      }
    }
    stim[static_cast<std::size_t>(cycle++)] = s;
    for (int i = 0; i < kAfterStart; ++i) {
      Stim idle;
      idle.rst_n = true;
      idle.start = false;
      idle.key = s.key;  // held, as the RTL samples i_key every cycle
      stim[static_cast<std::size_t>(cycle++)] = idle;
    }
  }

  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(cycle)].rst_n = false;
    ++cycle;
  }
  for (; cycle < kNumCycles; ++cycle) {
    stim[static_cast<std::size_t>(cycle)].rst_n = true;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_async_n{"rst_async_n"};
  sc_core::sc_out<bool> i_start{"i_start"};
  sc_core::sc_out<Key256> i_key{"i_key"};
  sc_core::sc_in<bool> o_idle{"o_idle"};
  sc_core::sc_in<bool> o_done{"o_done"};
  sc_core::sc_in<ExpandedKey> o_expanded_key{"o_expanded_key"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  std::vector<ExpandedKey> keys;
  std::vector<bool> idles;
  std::vector<bool> dones;

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    keys.assign(static_cast<std::size_t>(kNumCycles), ExpandedKey{});
    idles.assign(static_cast<std::size_t>(kNumCycles), false);
    dones.assign(static_cast<std::size_t>(kNumCycles), false);

    auto drive = [&](const Stim& s) {
      rst_async_n.write(s.rst_n);
      i_start.write(s.start);
      i_key.write(s.key);
    };
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        const std::size_t index = static_cast<std::size_t>(n - 1);
        keys[index] = o_expanded_key.read();
        idles[index] = o_idle.read();
        dones[index] = o_done.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    const std::size_t last = static_cast<std::size_t>(kNumCycles - 1);
    keys[last] = o_expanded_key.read();
    idles[last] = o_idle.read();
    dones[last] = o_done.read();

    dump(stim);
    check_fips();
    check_contract_view(stim);

    std::cout << "[sc] aes_ke M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void expect(bool condition, const std::string& message) {
    if (!condition) {
      ++failures;
      std::cout << "[sc] FAIL: " << message << "\n";
    }
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " key_bits=256 out_bits=1920\n";
    for (const Stim& s : stim) {
      sf << (s.rst_n ? 1 : 0) << ' ' << (s.start ? 1 : 0);
      for (int i = 0; i < 8; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x", s.key.word[static_cast<std::size_t>(i)]);
        sf << word;
      }
      sf << '\n';
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << " words=60\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const std::size_t index = static_cast<std::size_t>(n);
      of << (idles[index] ? 1 : 0) << ' ' << (dones[index] ? 1 : 0);
      for (int w = 0; w < Params::kWords; ++w) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x",
                      keys[index].word[static_cast<std::size_t>(w)]);
        of << word;
      }
      of << '\n';
    }
  }

  // Independent oracle: FIPS-197 A.3 round keys for the standard test key.
  void check_fips() {
    AesKeRequest request;
    request.key.word = kFipsKey;
    const ExpandedKey expected = AesKeContractView<>::apply(request).expanded_key;
    for (int w = 0; w < Params::kWords; ++w) {
      if (expected.word[static_cast<std::size_t>(w)] !=
          kFipsExpanded[static_cast<std::size_t>(w)]) {
        char line[128];
        std::snprintf(line, sizeof(line),
                      "AES-256 expansion disagrees with FIPS-197 at word %d: got %08x "
                      "want %08x",
                      w, expected.word[static_cast<std::size_t>(w)],
                      kFipsExpanded[static_cast<std::size_t>(w)]);
        expect(false, line);
        return;
      }
    }
    // And the pipeline must actually produce it.
    bool seen = false;
    for (const ExpandedKey& key : keys) {
      seen = seen || (key.word == expected.word);
    }
    expect(seen, "M_P never produced the FIPS-197 expanded key");
  }

  // M_A/M_P agreement once the 14-step wavefront has settled.
  void check_contract_view(const std::vector<Stim>& stim) {
    for (int k = 0; k < 2; ++k) {
      const int start = kResetCycles + k * (1 + kAfterStart);
      const int settled = start + Params::kSteps;
      AesKeRequest request;
      request.key = stim[static_cast<std::size_t>(start)].key;
      const ExpandedKey expected = AesKeContractView<>::apply(request).expanded_key;
      const std::size_t index = static_cast<std::size_t>(settled);
      if (!(keys[index].word == expected.word)) {
        expect(false, "M_A/M_P mismatch at cycle " + std::to_string(settled));
      }
      expect(dones[index], "o_done not asserted at cycle " + std::to_string(settled));
      expect(!idles[index], "o_idle still asserted at cycle " + std::to_string(settled));
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<bool> rst_async_n;
  sc_core::sc_signal<bool> i_start;
  sc_core::sc_signal<Key256> i_key;
  sc_core::sc_signal<bool> o_idle;
  sc_core::sc_signal<bool> o_done;
  sc_core::sc_signal<ExpandedKey> o_expanded_key;

  ScClock clock("clock");
  AesKeCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.clk(clk);
  dut.rst_async_n(rst_async_n);
  dut.i_start(i_start);
  dut.i_key(i_key);
  dut.o_idle(o_idle);
  dut.o_done(o_done);
  dut.o_expanded_key(o_expanded_key);
  driver.clk(clk);
  driver.rst_async_n(rst_async_n);
  driver.i_start(i_start);
  driver.i_key(i_key);
  driver.o_idle(o_idle);
  driver.o_done(o_done);
  driver.o_expanded_key(o_expanded_key);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
