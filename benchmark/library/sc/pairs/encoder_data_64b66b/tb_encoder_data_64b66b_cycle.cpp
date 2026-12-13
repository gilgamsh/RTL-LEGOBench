// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the encoder_data_64b66b companion pair.
//   1. drives reset, data cycles, control cycles and random words, dumps
//      build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on every cycle;
//   3. re-checks the hand-derived header rule from the contract: sync 01 with a
//      pass-through payload for an all-zero control word, sync 10 with a zeroed
//      payload otherwise.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "encoder_data_64b66b_arch.h"
#include "encoder_data_64b66b_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::encoder_data_64b66b::EncodeRequest;
using cbb_sc::encoder_data_64b66b::EncodeResponse;
using cbb_sc::encoder_data_64b66b::EncoderDataArch;
using cbb_sc::encoder_data_64b66b::EncoderDataContractView;
using cbb_sc::encoder_data_64b66b::EncoderDataCycle;
using cbb_sc::encoder_data_64b66b::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kRunCycles = 60;
constexpr int kResetPulse = 2;
constexpr int kDrain = 2;
constexpr int kNumCycles = kResetCycles + kRunCycles + kResetPulse + kDrain;

struct Stim {
  bool rst = false;
  std::uint64_t data = 0;
  std::uint64_t control = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  std::uint32_t state = 0x64B6u;
  for (int i = 0; i < kResetCycles; ++i) {
    stim[static_cast<std::size_t>(i)].rst = true;
  }
  for (int n = kResetCycles; n < kResetCycles + kRunCycles; ++n) {
    const int i = n - kResetCycles;
    Stim s;
    s.data = (static_cast<std::uint64_t>(lcg(state)) << 32) | lcg(state);
    s.data &= Params::kDataMask;
    // Alternate data cycles (control == 0) with control cycles.
    s.control = (i % 2 == 0) ? 0 : (1u << (i % 8));
    if (i % 11 == 7) {
      s.control = 0xFFu;  // the all-ones control word
    }
    stim[static_cast<std::size_t>(n)] = s;
  }
  for (int i = 0; i < kResetPulse; ++i) {
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + i)].rst = true;
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.data = 0xA5A5A5A5A5A5A5A5ull;
    s.control = (i == 0) ? 0u : 1u;
    stim[static_cast<std::size_t>(kResetCycles + kRunCycles + kResetPulse + i)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<std::uint64_t> data_in{"data_in"};
  sc_core::sc_out<std::uint64_t> control_in{"control_in"};
  sc_core::sc_in<std::uint64_t> data_out_sync{"data_out_sync"};
  sc_core::sc_in<std::uint64_t> data_out_payload{"data_out_payload"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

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

  void run() {
    const std::vector<Stim> stim = build_stimulus();
    syncs.assign(static_cast<std::size_t>(kNumCycles), 0);
    payloads.assign(static_cast<std::size_t>(kNumCycles), 0);
    drive(stim[0]);
    for (int n = 0; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      if (n > 0) {
        record(static_cast<std::size_t>(n - 1));
      }
      drive(stim[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump(stim);
    check_contract_view(stim);
    check_header_rule(stim);

    std::cout << "[sc] encoder_data_64b66b M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void record(std::size_t index) {
    syncs[index] = data_out_sync.read();
    payloads[index] = data_out_payload.read();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " data_width=" << Params::kDataWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %016llx %02llx\n", s.rst ? 1 : 0,
                    static_cast<unsigned long long>(s.data),
                    static_cast<unsigned long long>(s.control));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      char line[64];
      std::snprintf(line, sizeof(line), "%x %016llx\n",
                    static_cast<unsigned>(syncs[static_cast<std::size_t>(n)]),
                    static_cast<unsigned long long>(payloads[static_cast<std::size_t>(n)]));
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    EncoderDataContractView<> view;
    for (int n = 0; n < kNumCycles; ++n) {
      EncodeRequest request;
      request.rst = stim[static_cast<std::size_t>(n)].rst;
      request.data = stim[static_cast<std::size_t>(n)].data;
      request.control = stim[static_cast<std::size_t>(n)].control;
      const EncodeResponse expected = view.apply(request);
      expect(syncs[static_cast<std::size_t>(n)] == expected.sync_word &&
                 payloads[static_cast<std::size_t>(n)] == expected.encoded_data,
             "M_A/M_P mismatch at cycle " + std::to_string(n));
    }
  }

  // The contract's sync-header rule, checked against the stimulus directly.
  void check_header_rule(const std::vector<Stim>& stim) {
    int data_cycles = 0;
    int control_cycles = 0;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim[static_cast<std::size_t>(n)];
      if (s.rst) {
        expect(syncs[static_cast<std::size_t>(n)] == 0 &&
                   payloads[static_cast<std::size_t>(n)] == 0,
               "reset did not clear the encoder output at cycle " + std::to_string(n));
        continue;
      }
      const std::uint64_t sync = syncs[static_cast<std::size_t>(n)];
      const std::uint64_t payload = payloads[static_cast<std::size_t>(n)];
      if (s.control == 0) {
        ++data_cycles;
        expect(sync == Params::kDataSync, "data cycle did not use sync 01 at cycle " +
                                              std::to_string(n));
        expect(payload == s.data, "data cycle did not pass the payload at cycle " +
                                      std::to_string(n));
      } else {
        ++control_cycles;
        expect(sync == Params::kControlSync,
               "control cycle did not use sync 10 at cycle " + std::to_string(n));
        expect(payload == 0, "control cycle did not zero the payload at cycle " +
                                 std::to_string(n));
      }
    }
    expect(data_cycles > 0 && control_cycles > 0,
           "stimulus did not cover both data and control cycles");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> syncs;
  std::vector<std::uint64_t> payloads;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<EncodeRequest> req{"req"};
  sc_core::sc_fifo_in<EncodeResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    EncoderDataContractView<> view;
    for (int i = 0; i < 12; ++i) {
      EncodeRequest request;
      request.rst = false;
      request.control = (i % 3 == 0) ? 0u : (1u << (i % 8));
      request.data = 0x0102030405060708ull * static_cast<unsigned>(i + 1);
      req.write(request);
      const EncodeResponse got = rsp.read();
      const EncodeResponse expected = view.apply(request);
      if (got.sync_word != expected.sync_word ||
          got.encoded_data != expected.encoded_data) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] encoder_data_64b66b M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<std::uint64_t> data_in{"data_in"};
  sc_core::sc_signal<std::uint64_t> control_in{"control_in"};
  sc_core::sc_signal<std::uint64_t> data_out_sync{"data_out_sync"};
  sc_core::sc_signal<std::uint64_t> data_out_payload{"data_out_payload"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EncoderDataCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.data_in(data_in);
  dut.control_in(control_in);
  dut.data_out_sync(data_out_sync);
  dut.data_out_payload(data_out_payload);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.data_in(data_in);
  driver.control_in(control_in);
  driver.data_out_sync(data_out_sync);
  driver.data_out_payload(data_out_payload);

  sc_core::sc_fifo<EncodeRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<EncodeResponse> arch_rsp{"arch_rsp", 4};
  EncoderDataArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] ENCODER_DATA_64B66B PAIR PASS\n"
                              : "[sc] ENCODER_DATA_64B66B PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
