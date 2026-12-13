// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the decoder_data_control_64b66b companion pair.
//   1. drives every valid type field with a matching and a non-matching
//      payload, an invalid type field, a data-sync line, both invalid sync
//      headers and hold periods, then dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view on every accepted cycle;
//   3. re-checks the contract properties: outputs hold while valid is low, the
//      sync-error flag tracks the sync header, and the type/control errors are
//      reported one cycle after the line is accepted.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "decoder_data_control_64b66b_arch.h"
#include "decoder_data_control_64b66b_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::decoder_data_control_64b66b::DecodeRequest;
using cbb_sc::decoder_data_control_64b66b::DecodeResponse;
using cbb_sc::decoder_data_control_64b66b::DecoderArch;
using cbb_sc::decoder_data_control_64b66b::DecoderContractView;
using cbb_sc::decoder_data_control_64b66b::DecoderCycle;
using cbb_sc::decoder_data_control_64b66b::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kHoldCycles = 3;
constexpr int kResetPulse = 2;
constexpr int kDrain = 3;

struct Stim {
  bool rst = false;
  bool valid = false;
  std::uint64_t sync = 0;
  std::uint64_t type_field = 0;
  std::uint64_t payload = 0;
};

struct Frame {
  std::uint64_t sync;
  std::uint64_t type_field;
  std::uint64_t payload;
  bool valid;
};

std::vector<Frame> build_frames() {
  std::vector<Frame> frames;
  auto add = [&](std::uint64_t sync, std::uint64_t type, std::uint64_t payload,
                 bool valid) {
    frames.push_back(Frame{sync, type, payload, valid});
  };
  // Every valid control type with a matching payload (wrong_ctrl = 0).
  add(Params::kControlSync, 0x1Eu, 0x3C78F1E3C78F1Eull, true);
  add(Params::kControlSync, 0x33u, 0x00ABCDEF00000000ull, true);
  add(Params::kControlSync, 0x78u, 0x00070707070707ull, true);
  add(Params::kControlSync, 0x87u, 0x0ull, true);
  add(Params::kControlSync, 0x99u, 0x5Aull, true);
  add(Params::kControlSync, 0xAAu, 0x1234ull, true);
  add(Params::kControlSync, 0xB4u, 0x123456ull, true);
  add(Params::kControlSync, 0xCCu, 0x12345678ull, true);
  add(Params::kControlSync, 0xD2u, 0x123456789Aull, true);
  add(Params::kControlSync, 0xE1u, 0x123456789ABCull, true);
  add(Params::kControlSync, 0xFFu, 0x00112233445566ull, true);
  add(Params::kControlSync, 0x2Du, 0xF0000000ull, true);
  add(Params::kControlSync, 0x4Bu, 0xFull, true);
  add(Params::kControlSync, 0x55u, 0xFF000000ull, true);
  add(Params::kControlSync, 0x66u, 0x0F000000ull, true);
  // The same types with a payload that must raise the control error.
  add(Params::kControlSync, 0x1Eu, 0x11111111111111ull, true);
  add(Params::kControlSync, 0x33u, 0x1ull, true);
  add(Params::kControlSync, 0x87u, 0x1ull, true);
  add(Params::kControlSync, 0x99u, 0x100ull, true);
  add(Params::kControlSync, 0xAAu, 0x10000ull, true);
  add(Params::kControlSync, 0xB4u, 0x1000000ull, true);
  add(Params::kControlSync, 0xCCu, 0x100000000ull, true);
  add(Params::kControlSync, 0xD2u, 0x10000000000ull, true);
  add(Params::kControlSync, 0xE1u, 0x1000000000000ull, true);
  add(Params::kControlSync, 0x2Du, 0x1ull, true);
  add(Params::kControlSync, 0x4Bu, 0x0ull, true);
  add(Params::kControlSync, 0x55u, 0x0ull, true);
  add(Params::kControlSync, 0x66u, 0x0ull, true);
  // Invalid type fields under the control sync header.
  add(Params::kControlSync, 0x00u, 0x0ull, true);
  add(Params::kControlSync, 0x11u, 0x0ull, true);
  add(Params::kControlSync, 0xFEu, 0x0ull, true);
  // Data sync: the whole 64 bits pass through as {type, payload}.
  add(Params::kDataSync, 0x12u, 0x3456789ABCDEFull, true);
  add(Params::kDataSync, 0x00u, 0x0ull, true);
  // Invalid sync headers.
  add(0x0u, 0x1Eu, 0x3C78F1E3C78F1Eull, true);
  add(0x3u, 0x1Eu, 0x3C78F1E3C78F1Eull, true);
  // Hold periods: the outputs must not change while valid is low.
  add(Params::kControlSync, 0x11u, 0x1234ull, false);
  add(Params::kDataSync, 0x99u, 0x5678ull, false);
  return frames;
}

std::vector<Stim> build_stimulus(int* num_cycles) {
  std::vector<Stim> stim;
  for (int i = 0; i < kResetCycles; ++i) {
    Stim s;
    s.rst = true;
    stim.push_back(s);
  }
  for (const Frame& f : build_frames()) {
    for (int h = 0; h < kHoldCycles; ++h) {
      Stim s;
      s.valid = f.valid;
      s.sync = f.sync;
      s.type_field = f.type_field;
      s.payload = f.payload;
      stim.push_back(s);
    }
  }
  for (int i = 0; i < kResetPulse; ++i) {
    Stim s;
    s.rst = true;
    s.valid = true;
    s.sync = Params::kDataSync;
    stim.push_back(s);
  }
  for (int i = 0; i < kDrain; ++i) {
    Stim s;
    s.valid = true;
    s.sync = Params::kControlSync;
    s.type_field = 0x1Eu;
    s.payload = 0x3C78F1E3C78F1Eull;
    stim.push_back(s);
  }
  *num_cycles = static_cast<int>(stim.size());
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst{"rst"};
  sc_core::sc_out<bool> valid{"valid"};
  sc_core::sc_out<std::uint64_t> sync{"sync"};
  sc_core::sc_out<std::uint64_t> type_field{"type_field"};
  sc_core::sc_out<std::uint64_t> payload{"payload"};
  sc_core::sc_in<std::uint64_t> out_data{"out_data"};
  sc_core::sc_in<std::uint64_t> out_control{"out_control"};
  sc_core::sc_in<bool> out_sync_error{"out_sync_error"};
  sc_core::sc_in<bool> out_error{"out_error"};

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
    valid.write(s.valid);
    sync.write(s.sync);
    type_field.write(s.type_field);
    payload.write(s.payload);
  }

  void record(std::size_t index) {
    datas[index] = out_data.read();
    controls[index] = out_control.read();
    sync_errors[index] = out_sync_error.read();
    errors[index] = out_error.read();
  }

  void run() {
    const std::vector<Stim> stim = build_stimulus(&num_cycles);
    const std::size_t n = static_cast<std::size_t>(num_cycles);
    datas.assign(n, 0);
    controls.assign(n, 0);
    sync_errors.assign(n, false);
    errors.assign(n, false);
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
    check_hold(stim);
    check_sync_error(stim);

    std::cout << "[sc] decoder_data_control_64b66b M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << num_cycles << " data_width=" << Params::kDataWidth << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %x %02llx %014llx\n", s.rst ? 1 : 0,
                    s.valid ? 1 : 0, static_cast<unsigned>(s.sync),
                    static_cast<unsigned long long>(s.type_field),
                    static_cast<unsigned long long>(s.payload));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << num_cycles << "\n";
    for (int i = 0; i < num_cycles; ++i) {
      char line[64];
      std::snprintf(line, sizeof(line), "%016llx %02llx %d %d\n",
                    static_cast<unsigned long long>(datas[static_cast<std::size_t>(i)]),
                    static_cast<unsigned long long>(controls[static_cast<std::size_t>(i)]),
                    sync_errors[static_cast<std::size_t>(i)] ? 1 : 0,
                    errors[static_cast<std::size_t>(i)] ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim) {
    for (int i = 0; i < num_cycles; ++i) {
      const Stim& s = stim[static_cast<std::size_t>(i)];
      if (!s.valid) {
        continue;  // the hold case is checked separately
      }
      DecodeRequest request;
      request.rst = s.rst;
      request.valid = true;
      request.sync = s.sync;
      request.type_field = s.type_field;
      request.payload = s.payload;
      const DecodeResponse expected = DecoderContractView<>::apply(request);
      const std::size_t k = static_cast<std::size_t>(i);
      expect(datas[k] == expected.data && controls[k] == expected.control &&
                 sync_errors[k] == expected.sync_error && errors[k] == expected.error,
             "M_A/M_P mismatch at cycle " + std::to_string(i));
    }
  }

  // While valid is low every output must hold its previous value.
  void check_hold(const std::vector<Stim>& stim) {
    int held = 0;
    for (int i = 1; i < num_cycles; ++i) {
      const Stim& s = stim[static_cast<std::size_t>(i)];
      const Stim& prev = stim[static_cast<std::size_t>(i - 1)];
      if (s.rst || prev.rst || s.valid) {
        continue;
      }
      ++held;
      const std::size_t k = static_cast<std::size_t>(i);
      expect(datas[k] == datas[k - 1] && controls[k] == controls[k - 1] &&
                 sync_errors[k] == sync_errors[k - 1] && errors[k] == errors[k - 1],
             "outputs did not hold while valid was low at cycle " + std::to_string(i));
    }
    expect(held > 0, "stimulus never de-asserted valid");
  }

  void check_sync_error(const std::vector<Stim>& stim) {
    for (int i = 0; i < num_cycles; ++i) {
      const Stim& s = stim[static_cast<std::size_t>(i)];
      if (!s.valid || s.rst) {
        continue;
      }
      const bool expected = s.sync != Params::kDataSync && s.sync != Params::kControlSync;
      expect(sync_errors[static_cast<std::size_t>(i)] == expected,
             "sync_error wrong at cycle " + std::to_string(i));
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> datas;
  std::vector<std::uint64_t> controls;
  std::vector<bool> sync_errors;
  std::vector<bool> errors;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<DecodeRequest> req{"req"};
  sc_core::sc_fifo_in<DecodeResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    for (const Frame& f : build_frames()) {
      DecodeRequest request;
      request.rst = false;
      request.valid = f.valid;
      request.sync = f.sync;
      request.type_field = f.type_field;
      request.payload = f.payload;
      req.write(request);
      const DecodeResponse got = rsp.read();
      const DecodeResponse expected = DecoderContractView<>::apply(request);
      if (got.data != expected.data || got.control != expected.control ||
          got.sync_error != expected.sync_error || got.error != expected.error) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction on type 0x" << std::hex
                  << f.type_field << std::dec << "\n";
      }
    }
    std::cout << "[sc] decoder_data_control_64b66b M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst{"rst"};
  sc_core::sc_signal<bool> valid{"valid"};
  sc_core::sc_signal<std::uint64_t> sync{"sync"};
  sc_core::sc_signal<std::uint64_t> type_field{"type_field"};
  sc_core::sc_signal<std::uint64_t> payload{"payload"};
  sc_core::sc_signal<std::uint64_t> out_data{"out_data"};
  sc_core::sc_signal<std::uint64_t> out_control{"out_control"};
  sc_core::sc_signal<bool> out_sync_error{"out_sync_error"};
  sc_core::sc_signal<bool> out_error{"out_error"};

  ScClock clock{"clock"};
  clock.clk(clk);

  DecoderCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst(rst);
  dut.valid(valid);
  dut.in_sync(sync);
  dut.in_type(type_field);
  dut.in_payload(payload);
  dut.out_data(out_data);
  dut.out_control(out_control);
  dut.out_sync_error(out_sync_error);
  dut.out_error(out_error);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst(rst);
  driver.valid(valid);
  driver.sync(sync);
  driver.type_field(type_field);
  driver.payload(payload);
  driver.out_data(out_data);
  driver.out_control(out_control);
  driver.out_sync_error(out_sync_error);
  driver.out_error(out_error);

  sc_core::sc_fifo<DecodeRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<DecodeResponse> arch_rsp{"arch_rsp", 4};
  DecoderArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] DECODER_DATA_CONTROL_64B66B PAIR PASS\n"
                              : "[sc] DECODER_DATA_CONTROL_64B66B PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
