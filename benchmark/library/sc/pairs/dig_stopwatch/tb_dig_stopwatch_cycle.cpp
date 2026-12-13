// SPDX-License-Identifier: MIT
//
// Testbench for the dig_stopwatch companion pair.
//
//   1. runs the counter to its terminal 1:00:00 and past it, driving the M_P
//      companion and writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract step view cycle by cycle;
//   3. checks the contract-level rollover bookkeeping (60 minute pulses, one
//      hour pulse, a one-cycle beep) and exercises the M_A wrapper.
//
// Cycle convention (shared with tb_dig_stopwatch_cosim.sv): inputs are driven
// at a clk negedge, registers commit at the next posedge, outputs are recorded
// at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "dig_stopwatch_arch.h"
#include "dig_stopwatch_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::dig_stopwatch::DigStopwatchArch;
using cbb_sc::dig_stopwatch::DigStopwatchCycle;
using cbb_sc::dig_stopwatch::Params;
using cbb_sc::dig_stopwatch::WatchContractView;
using cbb_sc::dig_stopwatch::WatchRequest;
using cbb_sc::dig_stopwatch::WatchResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kIdleCycles = 3;
constexpr int kTickCycles = 3608;  // 3600 to reach 1:00:00, plus 8 to observe
constexpr int kMidReset = 2;
constexpr int kDrain = 4;
constexpr int kNumCycles =
    kResetCycles + kIdleCycles + kTickCycles + kMidReset + kDrain;

struct Stim {
  bool reset = false;
  bool tick = false;
};

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<bool> tick_1hz{"tick_1hz"};
  sc_core::sc_in<std::uint64_t> seconds{"seconds"};
  sc_core::sc_in<std::uint64_t> minutes{"minutes"};
  sc_core::sc_in<bool> hour{"hour"};
  sc_core::sc_in<bool> second_pulse{"second_pulse"};
  sc_core::sc_in<bool> minute_pulse{"minute_pulse"};
  sc_core::sc_in<bool> hour_pulse{"hour_pulse"};
  sc_core::sc_in<bool> beep{"beep"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void build() {
    stim_.assign(static_cast<std::size_t>(kNumCycles), Stim{});
    for (int i = 0; i < kResetCycles; ++i) {
      stim_[static_cast<std::size_t>(i)].reset = true;
    }
    for (int i = 0; i < kTickCycles; ++i) {
      stim_[static_cast<std::size_t>(kResetCycles + kIdleCycles + i)].tick = true;
    }
    for (int i = 0; i < kMidReset; ++i) {
      stim_[static_cast<std::size_t>(kResetCycles + kIdleCycles + kTickCycles + i)]
          .reset = true;
    }
    expected_.assign(static_cast<std::size_t>(kNumCycles), WatchResponse{});
    typename WatchContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      expected_[static_cast<std::size_t>(n)] =
          view.step(stim_[static_cast<std::size_t>(n)].reset,
                    stim_[static_cast<std::size_t>(n)].tick);
    }
  }

  void run() {
    build();
    outs_.assign(static_cast<std::size_t>(kNumCycles), WatchResponse{});

    drive(stim_[0]);
    for (int n = 1; n < kNumCycles; ++n) {
      wait(clk.negedge_event());
      record(static_cast<std::size_t>(n - 1));
      drive(stim_[static_cast<std::size_t>(n)]);
    }
    wait(clk.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump();
    check_contract_view();
    check_rollover_bookkeeping();
    std::cout << "[sc] dig_stopwatch M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    tick_1hz.write(s.tick);
  }

  void record(std::size_t index) {
    WatchResponse& o = outs_[index];
    o.seconds = seconds.read();
    o.minutes = minutes.read();
    o.hour = hour.read();
    o.second_pulse = second_pulse.read();
    o.minute_pulse = minute_pulse.read();
    o.hour_pulse = hour_pulse.read();
    o.beep = beep.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << "\n";
    for (const Stim& s : stim_) {
      char line[16];
      std::snprintf(line, sizeof(line), "%d %d\n", s.reset ? 1 : 0,
                    s.tick ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const WatchResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%02llx %02llx %d %d %d %d %d\n",
                    static_cast<unsigned long long>(o.seconds),
                    static_cast<unsigned long long>(o.minutes), o.hour ? 1 : 0,
                    o.second_pulse ? 1 : 0, o.minute_pulse ? 1 : 0,
                    o.hour_pulse ? 1 : 0, o.beep ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const WatchResponse& e = expected_[static_cast<std::size_t>(n)];
      const WatchResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.seconds == e.seconds, "M_A/M_P seconds mismatch" + tag);
      expect(g.minutes == e.minutes, "M_A/M_P minutes mismatch" + tag);
      expect(g.hour == e.hour, "M_A/M_P hour mismatch" + tag);
      expect(g.second_pulse == e.second_pulse, "M_A/M_P second_pulse mismatch" + tag);
      expect(g.minute_pulse == e.minute_pulse, "M_A/M_P minute_pulse mismatch" + tag);
      expect(g.hour_pulse == e.hour_pulse, "M_A/M_P hour_pulse mismatch" + tag);
      expect(g.beep == e.beep, "M_A/M_P beep mismatch" + tag);
    }
  }

  // Contract-level bookkeeping: reaching 1:00:00 produces 60 minute pulses,
  // exactly one hour pulse, and a beep held for exactly one cycle.
  void check_rollover_bookkeeping() {
    int minute_pulses = 0, hour_pulses = 0, second_pulses = 0, beeps = 0;
    for (const WatchResponse& o : outs_) {
      minute_pulses += o.minute_pulse ? 1 : 0;
      hour_pulses += o.hour_pulse ? 1 : 0;
      second_pulses += o.second_pulse ? 1 : 0;
      beeps += o.beep ? 1 : 0;
    }
    expect(minute_pulses == 60, "expected 60 minute pulses, got " +
                                    std::to_string(minute_pulses));
    expect(hour_pulses == 1,
           "expected 1 hour pulse, got " + std::to_string(hour_pulses));
    expect(second_pulses == Params::kTicksToTerminal,
           "expected 3600 second pulses, got " + std::to_string(second_pulses));
    expect(beeps == 1, "expected the beep to last one cycle, got " +
                           std::to_string(beeps));
    // The counter saturates at the terminal 1:00:00 (check the last tick
    // cycle, before the trailing reset pulse clears the outputs).
    const WatchResponse& last =
        outs_[static_cast<std::size_t>(kResetCycles + kIdleCycles + kTickCycles - 1)];
    expect(last.hour && last.minutes == 0 && last.seconds == 0,
           "counter did not reach the terminal 1:00:00");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<WatchResponse> expected_;
  std::vector<WatchResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<WatchRequest> req{"req"};
  sc_core::sc_fifo_in<WatchResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    typename WatchContractView<>::StepView view;
    for (int i = 0; i < 500; ++i) {
      WatchRequest request;
      request.tick = (i % 7) != 0;
      req.write(request);
      const WatchResponse got = rsp.read();
      const WatchResponse expected = view.step(false, request.tick);
      if (got.seconds != expected.seconds || got.minutes != expected.minutes ||
          got.hour != expected.hour || got.beep != expected.beep) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper transaction " << i << "\n";
      }
    }
    std::cout << "[sc] dig_stopwatch M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<bool> tick_1hz{"tick_1hz"};
  sc_core::sc_signal<std::uint64_t> seconds{"seconds"};
  sc_core::sc_signal<std::uint64_t> minutes{"minutes"};
  sc_core::sc_signal<bool> hour{"hour"};
  sc_core::sc_signal<bool> second_pulse{"second_pulse"};
  sc_core::sc_signal<bool> minute_pulse{"minute_pulse"};
  sc_core::sc_signal<bool> hour_pulse{"hour_pulse"};
  sc_core::sc_signal<bool> beep{"beep"};

  ScClock clock{"clock"};
  clock.clk(clk);

  DigStopwatchCycle<> dut{"dut"};
  dut.clk(clk);
  dut.reset(reset);
  dut.tick_1hz(tick_1hz);
  dut.seconds(seconds);
  dut.minutes(minutes);
  dut.hour(hour);
  dut.second_pulse(second_pulse);
  dut.minute_pulse(minute_pulse);
  dut.hour_pulse(hour_pulse);
  dut.beep(beep);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clk(clk);
  driver.reset(reset);
  driver.tick_1hz(tick_1hz);
  driver.seconds(seconds);
  driver.minutes(minutes);
  driver.hour(hour);
  driver.second_pulse(second_pulse);
  driver.minute_pulse(minute_pulse);
  driver.hour_pulse(hour_pulse);
  driver.beep(beep);

  sc_core::sc_fifo<WatchRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<WatchResponse> arch_rsp{"arch_rsp", 4};
  DigStopwatchArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] DIG_STOPWATCH PAIR PASS\n"
                              : "[sc] DIG_STOPWATCH PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
