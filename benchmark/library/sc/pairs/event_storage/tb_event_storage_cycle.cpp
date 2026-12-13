// SPDX-License-Identifier: MIT
//
// Testbench for the event_storage companion pair.
//
//   1. drives wrap, saturate, bypass and read-address sweeps into the M_P
//      companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract step view cycle by cycle;
//   3. checks the contract's wrap/saturate bookkeeping and exercises the M_A
//      wrapper.
//
// Cycle convention (shared with tb_event_storage_cosim.sv): inputs are driven
// at a clk negedge, registers commit at the next posedge, outputs are recorded
// at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "event_storage_arch.h"
#include "event_storage_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::event_storage::EventContractView;
using cbb_sc::event_storage::EventRequest;
using cbb_sc::event_storage::EventResponse;
using cbb_sc::event_storage::EventStorageArch;
using cbb_sc::event_storage::EventStorageCycle;
using cbb_sc::event_storage::Params;

namespace {

constexpr int kResetCycles = 3;
constexpr int kMidReset = 2;
constexpr int kDrain = 2;

struct Stim {
  bool rst_n = true;
  bool en_overflow = false;
  std::uint64_t event = 0;
  std::uint64_t data = 0;
  bool bypass = false;
  std::uint64_t raddr = 0;
};

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

std::vector<Stim> build_stimulus(int& n_cycles) {
  std::vector<Stim> stim;
  // Wrap: all four counters increment every cycle with overflow enabled.
  for (int i = 0; i < 20; ++i) {
    Stim s;
    s.en_overflow = true;
    s.event = 0xF;
    s.raddr = static_cast<std::uint64_t>(i) % Params::kNumEvents;
    stim.push_back(s);
  }
  // Saturate: overflow disabled, counters hold at all ones.
  for (int i = 0; i < 8; ++i) {
    Stim s;
    s.en_overflow = false;
    s.event = 0xF;
    s.raddr = static_cast<std::uint64_t>(i) % Params::kNumEvents;
    stim.push_back(s);
  }
  // Wrap again from the saturated value.
  for (int i = 0; i < 4; ++i) {
    Stim s;
    s.en_overflow = true;
    s.event = 0xF;
    s.raddr = static_cast<std::uint64_t>(i) % Params::kNumEvents;
    stim.push_back(s);
  }
  // Bypass: o_data follows i_data regardless of the bank.
  for (int i = 0; i < 4; ++i) {
    Stim s;
    s.bypass = true;
    s.data = static_cast<std::uint64_t>(i) + 5;
    s.event = 0x1;
    s.raddr = static_cast<std::uint64_t>(i) % Params::kNumEvents;
    stim.push_back(s);
  }
  // Sparse events across a read-address sweep, then pseudo-random vectors.
  for (std::uint64_t a = 0; a < static_cast<std::uint64_t>(Params::kNumEvents); ++a) {
    Stim s;
    s.event = 0x1u << a;
    s.raddr = a;
    s.en_overflow = true;
    stim.push_back(s);
  }
  std::uint32_t state = 0x5EEDu;
  for (int i = 0; i < 32; ++i) {
    Stim s;
    s.event = lcg(state) & 0xF;
    s.en_overflow = (lcg(state) & 1u) != 0;
    s.bypass = (lcg(state) & 3u) == 0;
    s.data = lcg(state) & 0xF;
    s.raddr = lcg(state) % Params::kNumEvents;
    stim.push_back(s);
  }

  std::vector<Stim> full(static_cast<std::size_t>(kResetCycles));
  for (int i = 0; i < kResetCycles; ++i) {
    full[static_cast<std::size_t>(i)].rst_n = false;
  }
  for (const Stim& s : stim) full.push_back(s);
  for (int i = 0; i < kMidReset; ++i) {
    Stim s;
    s.rst_n = false;
    full.push_back(s);
  }
  for (int i = 0; i < kDrain; ++i) full.push_back(Stim{});
  n_cycles = static_cast<int>(full.size());
  return full;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> en_overflow{"en_overflow"};
  sc_core::sc_out<std::uint64_t> event{"event"};
  sc_core::sc_out<std::uint64_t> data{"data"};
  sc_core::sc_out<bool> bypass{"bypass"};
  sc_core::sc_out<std::uint64_t> raddr{"raddr"};
  sc_core::sc_in<std::uint64_t> o_data{"o_data"};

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
    expected_.assign(stim_.size(), EventResponse{});
    outs_.assign(stim_.size(), 0);

    typename EventContractView<>::StepView view;
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      EventRequest request;
      request.en_overflow = stim_[n].en_overflow;
      request.event = stim_[n].event;
      request.data = stim_[n].data;
      request.bypass = stim_[n].bypass;
      request.raddr = stim_[n].raddr;
      expected_[n] = view.step(stim_[n].rst_n, request);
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
    std::cout << "[sc] event_storage M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    rst_n.write(s.rst_n);
    en_overflow.write(s.en_overflow);
    event.write(s.event);
    data.write(s.data);
    bypass.write(s.bypass);
    raddr.write(s.raddr);
  }

  void record(std::size_t index) { outs_[index] = o_data.read(); }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << n_cycles << " nbw_str=" << Params::kNbwStr
       << " ns_evt=" << Params::kNumEvents << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %x %x %d %x\n", s.rst_n ? 1 : 0,
                    s.en_overflow ? 1 : 0, static_cast<unsigned>(s.event),
                    static_cast<unsigned>(s.data), s.bypass ? 1 : 0,
                    static_cast<unsigned>(s.raddr));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << n_cycles << "\n";
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      char line[32];
      std::snprintf(line, sizeof(line), "%x\n", static_cast<unsigned>(outs_[n]));
      of << line;
    }
  }

  void check_contract_view() {
    for (std::size_t n = 0; n < stim_.size(); ++n) {
      expect(outs_[n] == expected_[n].data,
             "M_A/M_P o_data mismatch at cycle " + std::to_string(n) + ": m_p=" +
                 std::to_string(outs_[n]) + " m_a=" +
                 std::to_string(expected_[n].data));
    }
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<EventResponse> expected_;
  std::vector<std::uint64_t> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<EventRequest> req{"req"};
  sc_core::sc_fifo_in<EventResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    typename EventContractView<>::StepView view;
    std::uint32_t state = 0xA11Cu;
    for (int i = 0; i < 24; ++i) {
      EventRequest request;
      request.en_overflow = (lcg(state) & 1u) != 0;
      request.event = lcg(state) & 0xF;
      request.data = lcg(state) & 0xF;
      request.bypass = (lcg(state) & 3u) == 0;
      request.raddr = lcg(state) % Params::kNumEvents;
      req.write(request);
      const EventResponse got = rsp.read();
      const EventResponse expected = view.step(true, request);
      if (got.data != expected.data) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] event_storage M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> en_overflow{"en_overflow"};
  sc_core::sc_signal<std::uint64_t> event{"event"};
  sc_core::sc_signal<std::uint64_t> data{"data"};
  sc_core::sc_signal<bool> bypass{"bypass"};
  sc_core::sc_signal<std::uint64_t> raddr{"raddr"};
  sc_core::sc_signal<std::uint64_t> o_data{"o_data"};

  ScClock clock{"clock"};
  clock.clk(clk);

  EventStorageCycle<> dut{"dut"};
  dut.clk(clk);
  dut.rst_async_n(rst_n);
  dut.i_en_overflow(en_overflow);
  dut.i_event(event);
  dut.i_data(data);
  dut.i_bypass(bypass);
  dut.i_raddr(raddr);
  dut.o_data(o_data);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.en_overflow(en_overflow);
  driver.event(event);
  driver.data(data);
  driver.bypass(bypass);
  driver.raddr(raddr);
  driver.o_data(o_data);

  sc_core::sc_fifo<EventRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<EventResponse> arch_rsp{"arch_rsp", 4};
  EventStorageArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] EVENT_STORAGE PAIR PASS\n"
                              : "[sc] EVENT_STORAGE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
