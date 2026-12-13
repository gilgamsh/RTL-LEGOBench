// SPDX-License-Identifier: MIT
//
// Testbench for the rvx_mtimer companion pair.
//
//   1. drives a scripted bus sequence (enable CR, count, read both halves,
//      write mtimecmp low/high to raise the interrupt, overwrite mtime halves,
//      disable, reset) into the M_P companion, writing build/stim.txt +
//      build/sc_out.txt;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. asserts the contract behaviour independently: mtime advances by exactly
//      one per enabled cycle, mtimecmp halves are independent, irq follows
//      mtime >= mtimecmp, and reset restores the defaults.
//
// Cycle convention (shared with tb_rvx_mtimer_cosim.sv): inputs are driven
// at a clk negedge, registers commit at the next posedge, outputs are recorded
// at the following negedge. record(k) holds the outputs produced from the
// inputs driven at cycle k.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "rvx_mtimer_arch.h"
#include "rvx_mtimer_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_mtimer::MtimerContractView;
using cbb_sc::rvx_mtimer::MtimerRequest;
using cbb_sc::rvx_mtimer::MtimerResponse;
using cbb_sc::rvx_mtimer::Params;
using cbb_sc::rvx_mtimer::RvxMtimerArch;
using cbb_sc::rvx_mtimer::RvxMtimerCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kDrain = 3;

constexpr std::uint64_t A_CR = 0x00, A_MTIMEL = 0x04, A_MTIMEH = 0x08,
                      A_CMPL = 0x0C, A_CMPH = 0x10;

struct Stim {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
};

enum OpKind { kIdle, kRead, kWrite, kReset };

struct Op {
  OpKind kind;
  std::uint64_t address;
  std::uint64_t data;
};

const std::vector<Op>& script() {
  static const std::vector<Op> ops = {
      {kIdle, 0, 0},                 // 0
      {kWrite, A_CR, 0x1},           // 1: enable the timer
      {kIdle, 0, 0},                 // 2
      {kIdle, 0, 0},                 // 3
      {kIdle, 0, 0},                 // 4
      {kIdle, 0, 0},                 // 5
      {kIdle, 0, 0},                 // 6
      {kIdle, 0, 0},                 // 7
      {kIdle, 0, 0},                 // 8
      {kIdle, 0, 0},                 // 9
      {kIdle, 0, 0},                 // 10
      {kIdle, 0, 0},                 // 11
      {kRead, A_MTIMEL, 0},          // 12: first sample
      {kIdle, 0, 0},                 // 13
      {kIdle, 0, 0},                 // 14
      {kIdle, 0, 0},                 // 15
      {kIdle, 0, 0},                 // 16
      {kIdle, 0, 0},                 // 17
      {kIdle, 0, 0},                 // 18
      {kIdle, 0, 0},                 // 19
      {kIdle, 0, 0},                 // 20
      {kIdle, 0, 0},                 // 21
      {kRead, A_MTIMEL, 0},          // 22: second sample, 10 cycles later
      {kWrite, A_CMPL, 0xFFFFFFF0},  // 23
      {kRead, A_CMPL, 0},            // 24
      {kRead, A_CMPH, 0},            // 25: still the reset default
      {kWrite, A_CMPL, 0x0},         // 26
      {kWrite, A_CMPH, 0x0},         // 27: mtimecmp = 0 -> irq asserts
      {kIdle, 0, 0},                 // 28
      {kIdle, 0, 0},                 // 29
      {kIdle, 0, 0},                 // 30
      {kIdle, 0, 0},                 // 31
      {kRead, A_MTIMEH, 0},          // 32
      {kWrite, A_MTIMEL, 0x12345678},// 33
      {kRead, A_MTIMEL, 0},          // 34
      {kWrite, A_MTIMEH, 0x1},       // 35
      {kRead, A_MTIMEH, 0},          // 36
      {kRead, A_MTIMEL, 0},          // 37
      {kWrite, A_CR, 0x0},           // 38: disable
      {kIdle, 0, 0},                 // 39
      {kRead, A_MTIMEL, 0},          // 40
      {kIdle, 0, 0},                 // 41
      {kRead, A_MTIMEL, 0},          // 42: mtime has stopped
      {kReset, 0, 0},                // 43
      {kIdle, 0, 0},                 // 44
      {kRead, A_MTIMEL, 0},          // 45: cleared
      {kRead, A_CMPL, 0},            // 46: reset default
      {kRead, A_CR, 0},              // 47
  };
  return ops;
}

constexpr int kNumOps = 48;
constexpr int kNumCycles = kResetCycles + kNumOps + kDrain;

int cycle_of_op(int op_index) { return kResetCycles + op_index; }

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) stim[static_cast<std::size_t>(i)].reset = true;
  int cycle = kResetCycles;
  for (const Op& op : script()) {
    Stim s;
    s.address = op.address;
    switch (op.kind) {
      case kIdle: break;
      case kRead: s.read_request = true; break;
      case kWrite:
        s.write_request = true;
        s.write_data = op.data;
        s.write_strobe = 0xF;
        break;
      case kReset: s.reset = true; break;
    }
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_out<bool> read_request{"read_request"};
  sc_core::sc_out<std::uint64_t> write_data{"write_data"};
  sc_core::sc_out<std::uint64_t> write_strobe{"write_strobe"};
  sc_core::sc_out<bool> write_request{"write_request"};
  sc_core::sc_in<std::uint64_t> read_data{"read_data"};
  sc_core::sc_in<bool> read_response{"read_response"};
  sc_core::sc_in<bool> write_response{"write_response"};
  sc_core::sc_in<bool> irq{"irq"};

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
    stim_ = build_stimulus();
    expected_.assign(static_cast<std::size_t>(kNumCycles), MtimerResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), MtimerResponse{});

    typename MtimerContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      MtimerRequest request;
      request.reset = s.reset;
      request.address = s.address;
      request.read_request = s.read_request;
      request.write_data = s.write_data;
      request.write_strobe = s.write_strobe;
      request.write_request = s.write_request;
      expected_[static_cast<std::size_t>(n)] = view.step(request);
    }

    drive(stim_[0]);
    for (int n = 1; n < kNumCycles; ++n) {
      wait(clock.negedge_event());
      record(static_cast<std::size_t>(n - 1));
      drive(stim_[static_cast<std::size_t>(n)]);
    }
    wait(clock.negedge_event());
    record(static_cast<std::size_t>(kNumCycles - 1));

    dump();
    check_contract_view();
    check_scripted_behaviour();
    std::cout << "[sc] rvx_mtimer M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    rw_address.write(s.address);
    read_request.write(s.read_request);
    write_data.write(s.write_data);
    write_strobe.write(s.write_strobe);
    write_request.write(s.write_request);
  }

  void record(std::size_t index) {
    MtimerResponse& o = outs_[index];
    o.read_data = read_data.read();
    o.read_response = read_response.read();
    o.write_response = write_response.read();
    o.irq = irq.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %02llx %d %08llx %x %d\n",
                    s.reset ? 1 : 0,
                    static_cast<unsigned long long>(s.address),
                    s.read_request ? 1 : 0,
                    static_cast<unsigned long long>(s.write_data),
                    static_cast<unsigned>(s.write_strobe),
                    s.write_request ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const MtimerResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%08llx %d %d %d\n",
                    static_cast<unsigned long long>(o.read_data),
                    o.read_response ? 1 : 0, o.write_response ? 1 : 0,
                    o.irq ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const MtimerResponse& e = expected_[static_cast<std::size_t>(n)];
      const MtimerResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.read_data == e.read_data, "M_A/M_P read_data mismatch" + tag);
      expect(g.read_response == e.read_response, "M_A/M_P read_response mismatch" + tag);
      expect(g.write_response == e.write_response,
             "M_A/M_P write_response mismatch" + tag);
      expect(g.irq == e.irq, "M_A/M_P irq mismatch" + tag);
    }
  }

  void check_scripted_behaviour() {
    auto out_at = [this](int op_index) -> const MtimerResponse& {
      return outs_[static_cast<std::size_t>(cycle_of_op(op_index))];
    };
    // mtime advances by exactly one per enabled cycle: the samples at ops 12
    // and 22 are ten cycles apart with no writes in between.
    const std::uint64_t v1 = out_at(12).read_data;
    const std::uint64_t v2 = out_at(22).read_data;
    expect(v2 == v1 + 10, "mtime did not advance by one per enabled cycle: v1=" +
                              std::to_string(v1) + " v2=" + std::to_string(v2));
    // mtimecmp halves are written independently.
    expect(out_at(24).read_data == 0xFFFFFFF0u, "mtimecmp low half write failed");
    expect(out_at(25).read_data == 0xFFFFFFFFu, "mtimecmp high half changed unexpectedly");
    // irq is low while mtimecmp is huge and asserts once mtimecmp reaches zero.
    expect(!out_at(25).irq, "irq asserted while mtime < mtimecmp");
    expect(out_at(28).irq, "irq did not assert after mtimecmp was cleared");
    expect(out_at(31).irq, "irq did not stay asserted");
    // mtime half writes land exactly and capture the pending increment.
    expect(out_at(34).read_data == 0x12345678u, "mtime low half write failed");
    expect(out_at(36).read_data == 0x1u, "mtime high half write failed");
    // The high-half write captured the pending increment (0x...78 -> 0x...79)
    // and the counter kept running on the following enabled cycle.
    expect(out_at(37).read_data == 0x1234567Bu,
           "mtime did not keep counting across the high-half write");
    // Disabling CR stops the counter.
    expect(out_at(42).read_data == out_at(40).read_data,
           "mtime kept counting after CR.en was cleared");
    // Reset restores the defaults.
    expect(out_at(45).read_data == 0, "reset did not clear mtime");
    expect(out_at(46).read_data == 0xFFFFFFFFu, "reset did not restore mtimecmp");
    expect(out_at(47).read_data == 0, "reset did not clear CR.en");
    int responses = 0;
    for (const MtimerResponse& o : outs_) {
      responses += o.read_response ? 1 : 0;
      responses += o.write_response ? 1 : 0;
    }
    expect(responses > 0, "no bus responses were observed");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<MtimerResponse> expected_;
  std::vector<MtimerResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<MtimerRequest> req{"req"};
  sc_core::sc_fifo_in<MtimerResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    // Enable, let it run, then read MTIMEL twice with a known gap.
    MtimerRequest request;
    request.address = A_CR;
    request.write_request = true;
    request.write_data = 1;
    request.write_strobe = 0xF;
    req.write(request);
    (void)rsp.read();
    for (int i = 0; i < 4; ++i) {
      request = MtimerRequest{};
      req.write(request);
      (void)rsp.read();
    }
    request = MtimerRequest{};
    request.address = A_MTIMEL;
    request.read_request = true;
    req.write(request);
    const std::uint64_t a = rsp.read().read_data;
    for (int i = 0; i < 3; ++i) {
      request = MtimerRequest{};
      req.write(request);
      (void)rsp.read();
    }
    request = MtimerRequest{};
    request.address = A_MTIMEL;
    request.read_request = true;
    req.write(request);
    const std::uint64_t b = rsp.read().read_data;
    // Four steps elapsed between the two reads, and mtime advances on each of
    // them (the read itself is an enabled cycle).
    if (b != a + 4) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper timer delta " << a << " -> " << b << "\n";
    }
    std::cout << "[sc] rvx_mtimer M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clock{"clock"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_signal<bool> read_request{"read_request"};
  sc_core::sc_signal<std::uint64_t> write_data{"write_data"};
  sc_core::sc_signal<std::uint64_t> write_strobe{"write_strobe"};
  sc_core::sc_signal<bool> write_request{"write_request"};
  sc_core::sc_signal<std::uint64_t> read_data{"read_data"};
  sc_core::sc_signal<bool> read_response{"read_response"};
  sc_core::sc_signal<bool> write_response{"write_response"};
  sc_core::sc_signal<bool> irq{"irq"};

  ScClock clk{"clk"};
  clk.clk(clock);

  RvxMtimerCycle<> dut{"dut"};
  dut.clock(clock);
  dut.reset(reset);
  dut.rw_address(rw_address);
  dut.read_request(read_request);
  dut.write_data(write_data);
  dut.write_strobe(write_strobe);
  dut.write_request(write_request);
  dut.read_data(read_data);
  dut.read_response(read_response);
  dut.write_response(write_response);
  dut.irq(irq);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clock(clock);
  driver.reset(reset);
  driver.rw_address(rw_address);
  driver.read_request(read_request);
  driver.write_data(write_data);
  driver.write_strobe(write_strobe);
  driver.write_request(write_request);
  driver.read_data(read_data);
  driver.read_response(read_response);
  driver.write_response(write_response);
  driver.irq(irq);

  sc_core::sc_fifo<MtimerRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<MtimerResponse> arch_rsp{"arch_rsp", 4};
  RvxMtimerArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RVX_MTIMER PAIR PASS\n"
                              : "[sc] RVX_MTIMER PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
