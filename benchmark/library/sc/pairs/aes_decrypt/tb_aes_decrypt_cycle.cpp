// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the aes_decrypt companion pair.
//
//   1. drives three blocks (two keys) and dumps build/stim.txt +
//      build/sc_out.txt for the RTL co-simulation;
//   2. checks M_P against M_A at every o_done;
//   3. checks M_A against the FIPS-197 C.3 known-answer vector (backwards)
//      and an encrypt/decrypt round trip, so a pass is evidence about AES-256
//      and not only about M_P matching M_A.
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
#include "aes_decrypt_arch.h"
#include "aes_decrypt_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::aes::Block128;
using cbb_sc::aes::Key256;
using cbb_sc::aes::kKatCiphertext128;
using cbb_sc::aes::kKatKey256;
using cbb_sc::aes::kKatPlaintext128;
using cbb_sc::aes_decrypt::AesDecryptContractView;
using cbb_sc::aes_decrypt::AesDecryptCycle;
using cbb_sc::aes_decrypt::AesRequest;
using cbb_sc::aes_decrypt::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kIdle = 45;      // idle cycles after each start pulse
constexpr int kBlocks = 3;
constexpr int kResetPulse = 2;
constexpr int kTail = 2;
constexpr int kNumCycles =
    kResetCycles + kBlocks * (1 + kIdle) + kResetPulse + kTail;

struct Stim {
  bool rst_n = true;
  bool update_key = false;
  bool start = false;
  Key256 key;
  Block128 data;
};

std::uint64_t lcg(std::uint64_t& state) {
  state = state * 6364136223846793005ull + 1442695040888963407ull;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint64_t state = 0xDEC0FFEEull;

  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }

  int cycle = kResetCycles;
  // The key the RTL currently holds; with i_update_key low the module keeps
  // using whatever was loaded last, so the stimulus must match that.
  Key256 loaded;
  loaded.word = kKatKey256;
  for (int b = 0; b < kBlocks; ++b) {
    Stim s;
    s.rst_n = true;
    s.start = true;
    s.update_key = (b != 1);  // block 1 reuses the key without re-expanding
    if (b == 0) {
      s.key.word = kKatKey256;
      s.data.word = kKatCiphertext128;
    } else {
      if (s.update_key) {
        for (int i = 0; i < 8; ++i) {
          loaded.word[static_cast<std::size_t>(i)] =
              static_cast<std::uint32_t>(lcg(state) >> 32);
        }
      }
      s.key = loaded;
      for (int i = 0; i < 4; ++i) {
        s.data.word[static_cast<std::size_t>(i)] =
            static_cast<std::uint32_t>(lcg(state) >> 32);
      }
    }
    stim[static_cast<std::size_t>(cycle++)] = s;
    for (int i = 0; i < kIdle; ++i) {
      Stim idle;
      idle.rst_n = true;
      idle.key = s.key;  // held, as the RTL samples i_key every cycle
      idle.data = s.data;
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
  sc_core::sc_out<bool> i_update_key{"i_update_key"};
  sc_core::sc_out<Key256> i_key{"i_key"};
  sc_core::sc_out<bool> i_start{"i_start"};
  sc_core::sc_out<Block128> i_data{"i_data"};
  sc_core::sc_in<bool> o_done{"o_done"};
  sc_core::sc_in<Block128> o_data{"o_data"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  std::vector<Block128> outs;
  std::vector<bool> dones;

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    outs.assign(static_cast<std::size_t>(kNumCycles), Block128{});
    dones.assign(static_cast<std::size_t>(kNumCycles), false);

    auto drive = [&](const Stim& s) {
      rst_async_n.write(s.rst_n);
      i_update_key.write(s.update_key);
      i_key.write(s.key);
      i_start.write(s.start);
      i_data.write(s.data);
    };
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        const std::size_t index = static_cast<std::size_t>(n - 1);
        outs[index] = o_data.read();
        dones[index] = o_done.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    const std::size_t last = static_cast<std::size_t>(kNumCycles - 1);
    outs[last] = o_data.read();
    dones[last] = o_done.read();

    dump(stim);
    check_fips();
    check_contract_view(stim);
    check_reset(stim);

    std::cout << "[sc] aes_decrypt M_P: " << failures << " failure(s)\n";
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
    sf << "# cycles=" << kNumCycles << " key_bits=256 data_bits=128\n";
    for (const Stim& s : stim) {
      sf << (s.rst_n ? 1 : 0) << ' ' << (s.update_key ? 1 : 0) << ' '
         << (s.start ? 1 : 0);
      for (int i = 0; i < 8; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x", s.key.word[static_cast<std::size_t>(i)]);
        sf << word;
      }
      for (int i = 0; i < 4; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x", s.data.word[static_cast<std::size_t>(i)]);
        sf << word;
      }
      sf << '\n';
    }

    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << " data_bits=128\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const std::size_t index = static_cast<std::size_t>(n);
      of << (dones[index] ? 1 : 0);
      for (int i = 0; i < 4; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x", outs[index].word[static_cast<std::size_t>(i)]);
        of << word;
      }
      of << '\n';
    }
  }

  // Independent oracle: FIPS-197 Appendix C.3, run backwards, plus an
  // encrypt/decrypt round trip that does not depend on the RTL at all.
  void check_fips() {
    AesRequest request;
    request.key.word = kKatKey256;
    request.data.word = kKatCiphertext128;
    const Block128 expected = AesDecryptContractView<>::apply(request).data;
    for (int i = 0; i < 4; ++i) {
      if (expected.word[static_cast<std::size_t>(i)] !=
          kKatPlaintext128[static_cast<std::size_t>(i)]) {
        expect(false, "AES-256 inverse disagrees with FIPS-197 C.3 at word " +
                          std::to_string(i));
        return;
      }
    }
    bool seen = false;
    for (int n = 0; n < kNumCycles; ++n) {
      seen = seen || (dones[static_cast<std::size_t>(n)] &&
                      outs[static_cast<std::size_t>(n)].word == kKatPlaintext128);
    }
    expect(seen, "M_P never produced the FIPS-197 C.3 plaintext");

    std::uint64_t state = 0x5EED1234ull;
    for (int t = 0; t < 3; ++t) {
      AesRequest r;
      for (int i = 0; i < 8; ++i) {
        r.key.word[static_cast<std::size_t>(i)] =
            static_cast<std::uint32_t>(lcg(state) >> 32);
      }
      for (int i = 0; i < 4; ++i) {
        r.data.word[static_cast<std::size_t>(i)] =
            static_cast<std::uint32_t>(lcg(state) >> 32);
      }
      const Block128 cipher = cbb_sc::aes::encrypt_block_256(r.key, r.data);
      AesRequest back;
      back.key = r.key;
      back.data = cipher;
      expect(AesDecryptContractView<>::apply(back).data.word == r.data.word,
             "AES-256 encrypt/decrypt round trip failed for test " + std::to_string(t));
    }
  }

  // M_A/M_P agreement at every o_done, for every block.
  void check_contract_view(const std::vector<Stim>& stim) {
    for (int b = 0; b < kBlocks; ++b) {
      const int start = kResetCycles + b * (1 + kIdle);
      AesRequest request;
      request.key = stim[static_cast<std::size_t>(start)].key;
      request.data = stim[static_cast<std::size_t>(start)].data;
      const Block128 expected = AesDecryptContractView<>::apply(request).data;

      int found = -1;
      for (int n = start; n < start + 1 + kIdle; ++n) {
        if (dones[static_cast<std::size_t>(n)]) {
          found = n;
          break;
        }
      }
      if (found < 0) {
        expect(false, "o_done never asserted for block " + std::to_string(b));
        continue;
      }
      if (!(outs[static_cast<std::size_t>(found)].word == expected.word)) {
        expect(false, "M_A/M_P mismatch for block " + std::to_string(b) + " at cycle " +
                          std::to_string(found));
      }
      // The RTL must settle inside the window: the key-expansion wavefront
      // plus 15 rounds. The exact count is recorded in pair.json.
      expect(found - start >= Params::kKeyExpandCycles &&
                 found - start <= kIdle,
             "o_done latency for block " + std::to_string(b) + " was " +
                 std::to_string(found - start) + ", expected within [" +
                 std::to_string(Params::kKeyExpandCycles) + ", " +
                 std::to_string(kIdle) + "]");
    }
  }

  void check_reset(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (stim[static_cast<std::size_t>(n)].rst_n) {
        continue;
      }
      const std::size_t index = static_cast<std::size_t>(n);
      if (dones[index] || !(outs[index].word == Block128{}.word)) {
        expect(false, "outputs not cleared by the asynchronous reset at cycle " +
                          std::to_string(n));
        return;
      }
    }
  }
};

int sc_main(int argc, char** argv) {
  const std::string stim_path = argc > 1 ? argv[1] : "build/stim.txt";
  const std::string out_path = argc > 2 ? argv[2] : "build/sc_out.txt";

  sc_core::sc_signal<bool> clk;
  sc_core::sc_signal<bool> rst_async_n;
  sc_core::sc_signal<bool> i_update_key;
  sc_core::sc_signal<Key256> i_key;
  sc_core::sc_signal<bool> i_start;
  sc_core::sc_signal<Block128> i_data;
  sc_core::sc_signal<bool> o_done;
  sc_core::sc_signal<Block128> o_data;

  ScClock clock("clock");
  AesDecryptCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.clk(clk);
  dut.rst_async_n(rst_async_n);
  dut.i_update_key(i_update_key);
  dut.i_key(i_key);
  dut.i_start(i_start);
  dut.i_data(i_data);
  dut.o_done(o_done);
  dut.o_data(o_data);
  driver.clk(clk);
  driver.rst_async_n(rst_async_n);
  driver.i_update_key(i_update_key);
  driver.i_key(i_key);
  driver.i_start(i_start);
  driver.i_data(i_data);
  driver.o_done(o_done);
  driver.o_data(o_data);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
