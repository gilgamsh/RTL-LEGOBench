// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the encoder_control_64b66b companion pair.
//   1. drives every control word from the RTL table with a matching and a
//      non-matching payload, plus random words, and dumps build/stim.txt +
//      build/sc_out.txt;
//   2. checks M_P against the M_A contract view on the held vectors;
//   3. re-checks the hand-derived table entries (including the 8'b11110000
//      default that writes 56'hFFFFFFF) and the sync header rule.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "encoder_control_64b66b_arch.h"
#include "encoder_control_64b66b_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::encoder_control_64b66b::ControlEncodeRequest;
using cbb_sc::encoder_control_64b66b::ControlEncodeResponse;
using cbb_sc::encoder_control_64b66b::ctrl_words_for;
using cbb_sc::encoder_control_64b66b::EncoderControlArch;
using cbb_sc::encoder_control_64b66b::EncoderControlContractView;
using cbb_sc::encoder_control_64b66b::EncoderControlCycle;
using cbb_sc::encoder_control_64b66b::Params;
using cbb_sc::encoder_control_64b66b::type_field_for;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 3;
constexpr int kResetPulse = 2;
constexpr int kDrain = 3;

struct Stim {
  bool rst = false;
  std::uint64_t data = 0;
  std::uint64_t control = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus(int* num_vectors, int* num_cycles) {
  // (control word, matching payload) pairs taken from the RTL table.
  const std::uint64_t k07 = 0x0707070707070707ull;
  const std::uint64_t kFe = 0xFEFEFEFEFEFEFEFEull;
  const std::uint64_t kFd = 0x07070707070707FDull;
  const struct {
    std::uint64_t control;
    std::uint64_t data;
  } table[] = {
      // Matching payloads: each pattern sits in the field slice the RTL tests.
      {0xFFu, k07}, {0xFFu, kFe}, {0xFFu, kFd}, {0xFFu, 0u},
      {0x1Fu, 0xFB07070707ull}, {0x1Fu, 0x9C07070707ull}, {0x1Fu, 0u},
      {0x01u, 0xFBu}, {0x01u, 0u},
      {0xFEu, 0x070707070707FD00ull}, {0xFEu, 0u},
      {0xFCu, 0x0707070707FD0000ull}, {0xFCu, 0u},
      {0xF8u, 0x07070707FD000000ull}, {0xF8u, 0u},
      {0xF0u, 0x070707FD00000000ull}, {0xF0u, 0u},
      {0xE0u, 0x0707FD0000000000ull}, {0xE0u, 0u},
      {0xC0u, 0x07FD000000000000ull}, {0xC0u, 0u},
      {0x80u, 0xFD00000000000000ull}, {0x80u, 0u},
      {0xF1u, 0x070707070000009Cull}, {0xF1u, 0u},
      {0x11u, 0x9C0000009Cull}, {0x11u, 0xFB0000009Cull}, {0x11u, 0u},
  };
  const int n_table = static_cast<int>(sizeof(table) / sizeof(table[0]));

  std::vector<Stim> stim;
  for (int i = 0; i < kResetCycles; ++i) {
    Stim s;
    s.rst = true;
    stim.push_back(s);
  }
  for (int i = 0; i < n_table; ++i) {
    for (int h = 0; h < kHoldCycles; ++h) {
      Stim s;
      s.data = table[i].data;
      s.control = table[i].control;
      stim.push_back(s);
    }
  }
  // Random control words and payloads.
  std::uint32_t state = 0xC7C7u;
  for (int i = 0; i < 30; ++i) {
    Stim s;
    s.data = (static_cast<std::uint64_t>(lcg(state)) << 32) | lcg(state);
    s.data &= Params::kDataMask;
    s.control = lcg(state) & Params::kControlMask;
    if (i % 3 == 0) {
      s.control = static_cast<std::uint64_t>(lcg(state) % 12u) == 0 ? 0xF0u : s.control;
    }
    stim.push_back(s);
  }
  for (int i = 0; i < kResetPulse; ++i) {
    Stim s;
    s.rst = true;
    s.control = 0xFFu;
    s.data = k07;
    stim.push_back(s);
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.control = 0x01u;
    s.data = 0xFBu;
    stim.push_back(s);
  }
  *num_vectors = n_table + 10;
  *num_cycles = static_cast<int>(stim.size());
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> control_in{"control_in"};
  sc_core::sc_in<std::uint64_t> out_sync{"out_sync"};
  sc_core::sc_in<std::uint64_t> out_type{"out_type"};
  sc_core::sc_in<std::uint64_t> out_words{"out_words"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;
  int num_cycles = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void drive(const Stim& s) {
    rst.write(s.rst);
    data_in.write(s.data);
    control_in.write(s.control);
  }

  void record(std::size_t index) {
    syncs[index] = out_sync.read();
    types[index] = out_type.read();
    words[index] = out_words.read();
  }

  void run() {
    int num_vectors = 0;
    const std::vector<Stim> stim = build_stimulus(&num_vectors, &num_cycles);
    const std::size_t n = static_cast<std::size_t>(num_cycles);
    syncs.assign(n, 0);
    types.assign(n, 0);
    words.assign(n, 0);
    drive(stim[0]);
    for (int i = 0; i < num_cycles; ++i) {
      wait(clk.negedge_event());
      if (i > 0) {
        record(static_cast<std::size_t>(i - 1));
      }
      drive(stim[static_cast<std::size_t>(i)]);
    }
    wait(clk.negedge_event());
    record(n - 1);

    dump(stim);
    check_contract_view(stim);
    check_sync_header(stim);
    check_table_entries();

    std::cout << "[sc] encoder_control_64b66b M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << num_cycles << " data_width=" << Params::kDataWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %016llx %02llx\n", s.rst ? 1 : 0,
                    static_cast<unsigned long long>(s.data),
                    static_cast<unsigned long long>(s.control));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << num_cycles << "\n";
    for (int i = 0; i < num_cycles; ++i) {
      char line[64];
      std::snprintf(line, sizeof(line), "%x %02llx %014llx\n",
                    static_cast<unsigned>(syncs[static_cast<std::size_t>(i)]),
                    static_cast<unsigned long long>(types[static_cast<std::size_t>(i)]),
                    static_cast<unsigned long long>(words[static_cast<std::size_t>(i)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    EncoderControlContractView<> view;
    for (int i = 0; i < num_cycles; ++i) {
      ControlEncodeRequest request;
      request.rst = stim[static_cast<std::size_t>(i)].rst;
      request.data = stim[static_cast<std::size_t>(i)].data;
      request.control = stim[static_cast<std::size_t>(i)].control;
      const ControlEncodeResponse expected = view.apply(request);
      expect(syncs[static_cast<std::size_t>(i)] == expected.sync_word &&
                 types[static_cast<std::size_t>(i)] == expected.type_field &&
                 words[static_cast<std::size_t>(i)] == expected.ctrl_words,
             "M_A/M_P mismatch at cycle " + std::to_string(i));
    }
  }

  void check_sync_header(const std::vector<Stim>& stim) {
    int data_cycles = 0;
    for (int i = 0; i < num_cycles; ++i) {
      if (stim[static_cast<std::size_t>(i)].rst) {
        expect(syncs[static_cast<std::size_t>(i)] == 0 &&
                   types[static_cast<std::size_t>(i)] == 0 &&
                   words[static_cast<std::size_t>(i)] == 0,
               "reset did not clear the encoder at cycle " + std::to_string(i));
        continue;
      }
      ++data_cycles;
      expect(syncs[static_cast<std::size_t>(i)] == Params::kControlSync,
             "control encoder did not emit sync 10 at cycle " + std::to_string(i));
    }
    expect(data_cycles > 0, "stimulus had no non-reset cycle");
  }

  // Hand-derived table entries, independent of both models.
  void check_table_entries() {
    struct Row {
      std::uint64_t control;
      std::uint64_t data;
      std::uint64_t type;
      std::uint64_t words;
    };
    const Row rows[] = {
        // 0xFF: two sync patterns map to 1E, the FD pattern to 87.
        {0xFFu, 0x0707070707070707ull, 0x1Eu, 0x00000000000000ull},
        // Eight 7-bit 7'h1E fields pack to 0x3C78F1E3C78F1E (not 0x1E1E...).
        {0xFFu, 0xFEFEFEFEFEFEFEFEull, 0x1Eu, 0x3C78F1E3C78F1Eull},
        {0xFFu, 0x07070707070707FDull, 0x87u, 0x00000000000000ull},
        // 0x1F: data[39:0] selects 33 / 2D, payload keeps data[63:40] and a 4-bit tag.
        {0x1Fu, 0xFB07070707ull, 0x33u, 0x00000000000000ull},
        {0x1Fu, 0xABCDFB07070707ull, 0x33u, 0x0000ABCD00000000ull},
        {0x1Fu, 0x9C07070707ull, 0x2Du, 0x000000F0000000ull},
        // 0x01: data[7:0] must be FB and the payload is data[63:8].
        {0x01u, 0xFBu, 0x78u, 0x00000000000000ull},
        {0x01u, 0x1234FB00000000FBull, 0x78u, 0x001234FB00000000ull},
        // 0xFE: data[63:8] must be 070707070707FD, payload is data[7:0].
        {0xFEu, 0x070707070707FD5Aull, 0x99u, 0x0000000000005Aull},
        // 0x80: data[63:56] must be FD, payload is data[55:0].
        {0x80u, 0xFD00000000000000ull, 0xFFu, 0x00000000000000ull},
        {0x80u, 0xFDAABBCCDDEEFF00ull, 0xFFu, 0x00AABBCCDDEEFF00ull},
        // 0x11: data[39:32]/data[7:0] select 55 / 66 and set an 8-bit tag.
        {0x11u, 0x9C0000009Cull, 0x55u, 0x000000FF000000ull},
        {0x11u, 0xFB0000009Cull, 0x66u, 0x0000000F000000ull},
        // 0xF1: keeps data[31:8] and appends 4'hF.
        {0x11u, 0x0ull, 0x00u, 0x00000000000000ull},
        {0xF1u, 0x070707070000009Cull, 0x4Bu, 0x0000000000000Full},
        // The unmatched 8'b11110000 branch writes 56'hFFFFFFF, not zero.
        {0xF0u, 0x0ull, 0x00u, 0x0000FFFFFFFull},
        // Unmatched payloads fall through to zero everywhere else.
        {0xFEu, 0x0ull, 0x00u, 0x00000000000000ull},
        {0xFCu, 0x0ull, 0x00u, 0x00000000000000ull},
        {0xF8u, 0x0ull, 0x00u, 0x00000000000000ull},
        {0xE0u, 0x0ull, 0x00u, 0x00000000000000ull},
        {0xC0u, 0x0ull, 0x00u, 0x00000000000000ull},
        {0x80u, 0x0ull, 0x00u, 0x00000000000000ull},
        {0xF1u, 0x0ull, 0x00u, 0x00000000000000ull},
    };
    for (const Row& r : rows) {
      expect(type_field_for(r.data, r.control) == r.type,
             "hand table type mismatch for control 0x" + hex(r.control) + " data 0x" +
                 hex(r.data));
      expect(ctrl_words_for(r.data, r.control) == r.words,
             "hand table words mismatch for control 0x" + hex(r.control) + " data 0x" +
                 hex(r.data));
    }
  }

  static std::string hex(std::uint64_t value) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%llx",
                  static_cast<unsigned long long>(value));
    return std::string(buffer);
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> syncs;
  std::vector<std::uint64_t> types;
  std::vector<std::uint64_t> words;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<ControlEncodeRequest> req{"req"};
  sc_core::sc_fifo_in<ControlEncodeResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    EncoderControlContractView<> view;
    for (int i = 0; i < 16; ++i) {
      ControlEncodeRequest request;
      request.rst = false;
      request.control = (i == 3) ? 0u : static_cast<std::uint64_t>(1u << (i % 8));
      request.data = (i % 4 == 0) ? 0xFBu : (0x0707070707070707ull * (i + 1));
      req.write(request);
      const ControlEncodeResponse got = rsp.read();
      const ControlEncodeResponse expected = view.apply(request);
      if (got.sync_word != expected.sync_word || got.type_field != expected.type_field ||
          got.ctrl_words != expected.ctrl_words) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] encoder_control_64b66b M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<std::uint64_t> data_in{"data_in"};
  sc_core::sc_signal<std::uint64_t> control_in{"control_in"};
  sc_core::sc_signal<std::uint64_t> out_sync{"out_sync"};
  sc_core::sc_signal<std::uint64_t> out_type{"out_type"};
  sc_core::sc_signal<std::uint64_t> out_words{"out_words"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EncoderControlCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.data_in(data_in);
  dut.control_in(control_in);
  dut.out_sync(out_sync);
  dut.out_type(out_type);
  dut.out_words(out_words);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.data_in(data_in);
  driver.control_in(control_in);
  driver.out_sync(out_sync);
  driver.out_type(out_type);
  driver.out_words(out_words);

  sc_core::sc_fifo<ControlEncodeRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<ControlEncodeResponse> arch_rsp{"arch_rsp", 4};
  EncoderControlArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] ENCODER_CONTROL_64B66B PAIR PASS\n"
                              : "[sc] ENCODER_CONTROL_64B66B PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
