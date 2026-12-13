// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the aes_dec_top companion pair.
//
//   1. drives blocks through all six cipher modes and dumps build/stim.txt +
//      build/sc_out.txt for the RTL co-simulation;
//   2. checks M_P against M_A at every completion;
//   3. checks ECB against the FIPS-197 C.3 known-answer vector, so a pass is
//      evidence about AES-256 and not only about M_P matching M_A.
//
// Handshake: a block is accepted on a cycle where o_done is already high
// (`i_start & o_done`). Each block therefore uses two cycles: one to set up the
// IV/mode/counter, one to assert i_start.
#include <systemc>

#include <array>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "aes_common.h"
#include "aes_dec_top_arch.h"
#include "aes_dec_top_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::aes::Block128;
using cbb_sc::aes::Key256;
using cbb_sc::aes::kKatCiphertext128;
using cbb_sc::aes::kKatKey256;
using cbb_sc::aes::kKatPlaintext128;
using cbb_sc::aes_dec_top::AesDecTopCycle;
using cbb_sc::aes_dec_top::AesDecTopContractView;
using cbb_sc::aes_dec_top::AesTopRequest;
using cbb_sc::aes_dec_top::kAesCbc;
using cbb_sc::aes_dec_top::kAesCfb;
using cbb_sc::aes_dec_top::kAesCtr;
using cbb_sc::aes_dec_top::kAesEcb;
using cbb_sc::aes_dec_top::kAesOfb;
using cbb_sc::aes_dec_top::kAesPcbc;
using cbb_sc::aes_dec_top::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kSetupCycles = 1;  // IV/mode/counter setup
constexpr int kIdle = 45;        // idle cycles after each accept
constexpr int kBlockCycles = kSetupCycles + 1 + kIdle;
constexpr int kResetPulse = 2;
constexpr int kTail = 2;

struct Block {
  std::uint8_t mode;
  std::uint32_t counter_reset;  // 1 = pulse i_reset_counter during setup
  std::uint32_t update_key;     // 1 = load this key with the block
  Key256 key;
  Block128 iv;
  Block128 ciphertext;
};

std::uint64_t lcg(std::uint64_t& state) {
  state = state * 6364136223846793005ull + 1442695040888963407ull;
  return state;
}

std::vector<Block> build_blocks() {
  std::vector<Block> blocks;
  std::uint64_t state = 0x70B0C0DEull;

  auto random_block = [&]() {
    Block128 b;
    for (int i = 0; i < 4; ++i) {
      b.word[static_cast<std::size_t>(i)] = static_cast<std::uint32_t>(lcg(state) >> 32);
    }
    return b;
  };
  auto random_key = [&]() {
    Key256 k;
    for (int i = 0; i < 8; ++i) {
      k.word[static_cast<std::size_t>(i)] = static_cast<std::uint32_t>(lcg(state) >> 32);
    }
    return k;
  };

  // Block 0: ECB with the FIPS-197 C.3 key and ciphertext, so the oracle
  // applies: the RTL must return the FIPS-197 plaintext.
  Block kat;
  kat.mode = kAesEcb;
  kat.counter_reset = 1;
  kat.update_key = 1;
  kat.key.word = kKatKey256;
  kat.iv = random_block();
  kat.ciphertext.word = kKatCiphertext128;
  blocks.push_back(kat);

  // The remaining blocks cover every mode; only block 0 loads a key, so the
  // rest exercise the "key persists" path.
  const std::uint8_t modes[] = {kAesCbc, kAesPcbc, kAesCfb, kAesOfb, kAesCtr, kAesEcb, kAesCbc};
  for (std::uint8_t mode : modes) {
    Block b;
    b.mode = mode;
    b.counter_reset = 1;
    b.update_key = 0;
    b.key.word = kKatKey256;  // must match what the RTL holds
    b.iv = random_block();
    b.ciphertext = random_block();
    blocks.push_back(b);
  }
  (void)random_key;
  return blocks;
}

constexpr int kBlocks = 8;
constexpr int kNumCycles =
    kResetCycles + kBlocks * kBlockCycles + kResetPulse + kTail;

struct Stim {
  bool rst_n = true;
  bool reset_counter = false;
  bool update_iv = false;
  bool update_mode = false;
  bool update_key = false;
  bool start = false;
  std::uint64_t mode = 0;
  Key256 key;
  Block128 iv;
  Block128 ciphertext;
};

std::vector<Stim> build_stimulus(const std::vector<Block>& blocks) {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst_n = false;
  }

  int cycle = kResetCycles;
  for (const Block& b : blocks) {
    Stim setup;
    setup.rst_n = true;
    setup.update_iv = true;
    setup.update_mode = true;
    setup.update_key = b.update_key != 0;
    setup.reset_counter = b.counter_reset != 0;
    setup.mode = b.mode;
    setup.key = b.key;
    setup.iv = b.iv;
    setup.ciphertext = b.ciphertext;
    stim[static_cast<std::size_t>(cycle++)] = setup;

    Stim accept = setup;
    accept.update_iv = false;
    accept.update_mode = false;
    // RTL: key_ff loads on `i_start & i_update_key & o_done`, so i_update_key
    // must still be high on the accept cycle, not only during setup.
    accept.update_key = b.update_key != 0;
    accept.reset_counter = false;
    accept.start = true;
    stim[static_cast<std::size_t>(cycle++)] = accept;

    for (int i = 0; i < kIdle; ++i) {
      Stim idle;
      idle.rst_n = true;
      idle.key = b.key;
      idle.iv = b.iv;
      idle.ciphertext = b.ciphertext;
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
  sc_core::sc_out<bool> i_reset_counter{"i_reset_counter"};
  sc_core::sc_out<bool> i_update_iv{"i_update_iv"};
  sc_core::sc_out<Block128> i_iv{"i_iv"};
  sc_core::sc_out<bool> i_update_mode{"i_update_mode"};
  sc_core::sc_out<std::uint64_t> i_mode{"i_mode"};
  sc_core::sc_out<bool> i_update_key{"i_update_key"};
  sc_core::sc_out<Key256> i_key{"i_key"};
  sc_core::sc_out<bool> i_start{"i_start"};
  sc_core::sc_out<Block128> i_ciphertext{"i_ciphertext"};
  sc_core::sc_in<bool> o_done{"o_done"};
  sc_core::sc_in<Block128> o_plaintext{"o_plaintext"};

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
    const std::vector<Block> blocks = build_blocks();
    const std::vector<Stim> stim = build_stimulus(blocks);
    outs.assign(static_cast<std::size_t>(kNumCycles), Block128{});
    dones.assign(static_cast<std::size_t>(kNumCycles), false);

    auto drive = [&](const Stim& s) {
      rst_async_n.write(s.rst_n);
      i_reset_counter.write(s.reset_counter);
      i_update_iv.write(s.update_iv);
      i_iv.write(s.iv);
      i_update_mode.write(s.update_mode);
      i_mode.write(s.mode);
      i_update_key.write(s.update_key);
      i_key.write(s.key);
      i_start.write(s.start);
      i_ciphertext.write(s.ciphertext);
    };
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        const std::size_t index = static_cast<std::size_t>(n - 1);
        outs[index] = o_plaintext.read();
        dones[index] = o_done.read();
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    const std::size_t last = static_cast<std::size_t>(kNumCycles - 1);
    outs[last] = o_plaintext.read();
    dones[last] = o_done.read();

    dump(stim);
    check_contract_view(blocks);
    check_fips(blocks);
    check_reset(stim);

    std::cout << "[sc] aes_dec_top M_P: " << failures << " failure(s)\n";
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
      sf << (s.rst_n ? 1 : 0) << ' ' << (s.reset_counter ? 1 : 0) << ' '
         << (s.update_iv ? 1 : 0) << ' ' << (s.update_mode ? 1 : 0) << ' '
         << (s.update_key ? 1 : 0) << ' ' << (s.start ? 1 : 0) << ' '
         << (s.mode & 0x7u);
      for (int i = 0; i < 8; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x", s.key.word[static_cast<std::size_t>(i)]);
        sf << word;
      }
      for (int i = 0; i < 4; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x", s.iv.word[static_cast<std::size_t>(i)]);
        sf << word;
      }
      for (int i = 0; i < 4; ++i) {
        char word[16];
        std::snprintf(word, sizeof(word), " %08x",
                      s.ciphertext.word[static_cast<std::size_t>(i)]);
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
        std::snprintf(word, sizeof(word), " %08x",
                      outs[index].word[static_cast<std::size_t>(i)]);
        of << word;
      }
      of << '\n';
    }
  }

  // The completion cycle of block b: the first cycle after the accept where
  // o_done is high again.
  int completion(const std::vector<Block>& blocks, int b) const {
    const int accept = kResetCycles + b * kBlockCycles + kSetupCycles;
    for (int n = accept + 1; n < accept + 1 + kIdle; ++n) {
      if (dones[static_cast<std::size_t>(n)]) {
        return n;
      }
    }
    return -1;
  }

  void check_contract_view(const std::vector<Block>& blocks) {
    for (std::size_t b = 0; b < blocks.size(); ++b) {
      const int done = completion(blocks, static_cast<int>(b));
      if (done < 0) {
        expect(false, "o_done never returned for block " + std::to_string(b));
        continue;
      }
      AesTopRequest request;
      request.key = blocks[b].key;
      request.ciphertext = blocks[b].ciphertext;
      request.iv = blocks[b].iv;
      request.mode = blocks[b].mode;
      request.counter = 0;  // every block resets the counter in setup
      const Block128 expected = AesDecTopContractView<>::apply(request).plaintext;
      if (!(outs[static_cast<std::size_t>(done)].word == expected.word)) {
        expect(false, "M_A/M_P mismatch for block " + std::to_string(b) + " mode " +
                          std::to_string(blocks[b].mode) + " at cycle " +
                          std::to_string(done));
      }
    }
  }

  // Independent oracle: block 0 is ECB with the FIPS-197 C.3 key.
  void check_fips(const std::vector<Block>& blocks) {
    const int done = completion(blocks, 0);
    if (done < 0) {
      return;
    }
    bool seen = false;
    for (int n = 0; n < kNumCycles; ++n) {
      seen = seen || (dones[static_cast<std::size_t>(n)] &&
                      outs[static_cast<std::size_t>(n)].word == kKatPlaintext128);
    }
    expect(seen, "ECB mode never produced the FIPS-197 C.3 plaintext");
  }

  void check_reset(const std::vector<Stim>& stim) {
    for (int n = 0; n < kNumCycles; ++n) {
      if (stim[static_cast<std::size_t>(n)].rst_n) {
        continue;
      }
      const std::size_t index = static_cast<std::size_t>(n);
      if (!dones[index]) {
        expect(false, "o_done low during asynchronous reset at cycle " +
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
  sc_core::sc_signal<bool> i_reset_counter;
  sc_core::sc_signal<bool> i_update_iv;
  sc_core::sc_signal<Block128> i_iv;
  sc_core::sc_signal<bool> i_update_mode;
  sc_core::sc_signal<std::uint64_t> i_mode;
  sc_core::sc_signal<bool> i_update_key;
  sc_core::sc_signal<Key256> i_key;
  sc_core::sc_signal<bool> i_start;
  sc_core::sc_signal<Block128> i_ciphertext;
  sc_core::sc_signal<bool> o_done;
  sc_core::sc_signal<Block128> o_plaintext;

  ScClock clock("clock");
  AesDecTopCycle<> dut("dut");
  CycleDriver driver("driver", stim_path, out_path);

  clock.clk(clk);
  dut.clk(clk);
  dut.rst_async_n(rst_async_n);
  dut.i_reset_counter(i_reset_counter);
  dut.i_update_iv(i_update_iv);
  dut.i_iv(i_iv);
  dut.i_update_mode(i_update_mode);
  dut.i_mode(i_mode);
  dut.i_update_key(i_update_key);
  dut.i_key(i_key);
  dut.i_start(i_start);
  dut.i_ciphertext(i_ciphertext);
  dut.o_done(o_done);
  dut.o_plaintext(o_plaintext);
  driver.clk(clk);
  driver.rst_async_n(rst_async_n);
  driver.i_reset_counter(i_reset_counter);
  driver.i_update_iv(i_update_iv);
  driver.i_iv(i_iv);
  driver.i_update_mode(i_update_mode);
  driver.i_mode(i_mode);
  driver.i_update_key(i_update_key);
  driver.i_key(i_key);
  driver.i_start(i_start);
  driver.i_ciphertext(i_ciphertext);
  driver.o_done(o_done);
  driver.o_plaintext(o_plaintext);

  sc_core::sc_start();
  return driver.failures == 0 ? 0 : 1;
}
