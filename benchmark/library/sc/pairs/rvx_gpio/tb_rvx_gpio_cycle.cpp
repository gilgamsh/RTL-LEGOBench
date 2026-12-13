// SPDX-License-Identifier: MIT
//
// Testbench for the rvx_gpio companion pair.
//
//   1. drives a scripted bus sequence (direct/set/clear writes, reads of every
//      mapped register, a byte-sized write, an unaligned write, a write to the
//      read-only input register, an unmapped read and a reset) into the M_P
//      companion, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. asserts the contract-level behaviour of each scripted step: set/clear
//      masks, word-strobe and alignment gating, read-only registers, held reads
//      and reset.
//
// Cycle convention (shared with tb_rvx_gpio_cosim.sv): inputs are driven at
// a clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge. record(k) holds the outputs produced from the inputs
// driven at cycle k.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "rvx_gpio_arch.h"
#include "rvx_gpio_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_gpio::GpioContractView;
using cbb_sc::rvx_gpio::GpioRequest;
using cbb_sc::rvx_gpio::GpioResponse;
using cbb_sc::rvx_gpio::Params;
using cbb_sc::rvx_gpio::RvxGpioArch;
using cbb_sc::rvx_gpio::RvxGpioCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kDrain = 3;
constexpr std::uint64_t kInputPattern = 0xA5;

struct Stim {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
  std::uint64_t gpio_input = kInputPattern;
};

enum OpKind { kIdle, kRead, kWrite, kReset };

struct Op {
  OpKind kind;
  std::uint64_t address;
  std::uint64_t data;
  std::uint64_t strobe;
};

// Register byte addresses (index << 2).
constexpr std::uint64_t A_IN = 0x00, A_OE = 0x04, A_OUT = 0x08, A_CLR = 0x0C,
                      A_SET = 0x10, A_UNMAPPED = 0x1C;

const std::vector<Op>& script() {
  static const std::vector<Op> ops = {
      {kIdle, 0, 0, 0},
      {kWrite, A_OE, 0xFF, 0xF},      // 1: oe = 0xFF
      {kRead, A_OE, 0, 0},            // 2
      {kWrite, A_OUT, 0x0F, 0xF},     // 3: out = 0x0F
      {kRead, A_OUT, 0, 0},           // 4
      {kWrite, A_SET, 0xF0, 0xF},     // 5: out |= 0xF0 -> 0xFF
      {kRead, A_OUT, 0, 0},           // 6
      {kWrite, A_CLR, 0x03, 0xF},     // 7: out &= ~0x03 -> 0xFC
      {kRead, A_OUT, 0, 0},           // 8
      {kWrite, A_OE, 0x00, 0x1},      // 9: byte write, ignored
      {kRead, A_OE, 0, 0},            // 10
      {kWrite, A_OUT + 2, 0x00, 0xF}, // 11: unaligned, ignored
      {kRead, A_OUT, 0, 0},           // 12
      {kWrite, A_IN, 0x11, 0xF},      // 13: read-only, ignored
      {kRead, A_IN, 0, 0},            // 14
      {kRead, A_UNMAPPED, 0, 0},      // 15: unmapped, read_data holds
      {kRead, A_CLR, 0, 0},           // 16: reads as zero
      {kRead, A_SET, 0, 0},           // 17: reads as zero
      {kReset, 0, 0, 0},              // 18
      {kIdle, 0, 0, 0},               // 19
      {kRead, A_OUT, 0, 0},           // 20: cleared by reset
  };
  return ops;
}

constexpr int kNumOps = 21;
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
        s.write_strobe = op.strobe;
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
  sc_core::sc_out<std::uint64_t> gpio_input{"gpio_input"};
  sc_core::sc_in<std::uint64_t> read_data{"read_data"};
  sc_core::sc_in<bool> read_response{"read_response"};
  sc_core::sc_in<bool> write_response{"write_response"};
  sc_core::sc_in<std::uint64_t> gpio_oe{"gpio_oe"};
  sc_core::sc_in<std::uint64_t> gpio_output{"gpio_output"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), GpioResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), GpioResponse{});

    typename GpioContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      GpioRequest request;
      request.reset = s.reset;
      request.address = s.address;
      request.read_request = s.read_request;
      request.write_data = s.write_data;
      request.write_strobe = s.write_strobe;
      request.write_request = s.write_request;
      request.gpio_input = s.gpio_input;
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
    std::cout << "[sc] rvx_gpio M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    rw_address.write(s.address);
    read_request.write(s.read_request);
    write_data.write(s.write_data);
    write_strobe.write(s.write_strobe);
    write_request.write(s.write_request);
    gpio_input.write(s.gpio_input);
  }

  void record(std::size_t index) {
    GpioResponse& o = outs_[index];
    o.read_data = read_data.read();
    o.read_response = read_response.read();
    o.write_response = write_response.read();
    o.gpio_oe = gpio_oe.read();
    o.gpio_output = gpio_output.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " gpio_width=" << Params::kGpioWidth << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %02llx %d %02llx %x %d %02llx\n",
                    s.reset ? 1 : 0,
                    static_cast<unsigned long long>(s.address),
                    s.read_request ? 1 : 0,
                    static_cast<unsigned long long>(s.write_data),
                    static_cast<unsigned>(s.write_strobe),
                    s.write_request ? 1 : 0,
                    static_cast<unsigned long long>(s.gpio_input));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const GpioResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%08llx %d %d %02llx %02llx\n",
                    static_cast<unsigned long long>(o.read_data),
                    o.read_response ? 1 : 0, o.write_response ? 1 : 0,
                    static_cast<unsigned long long>(o.gpio_oe),
                    static_cast<unsigned long long>(o.gpio_output));
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const GpioResponse& e = expected_[static_cast<std::size_t>(n)];
      const GpioResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.read_data == e.read_data, "M_A/M_P read_data mismatch" + tag);
      expect(g.read_response == e.read_response, "M_A/M_P read_response mismatch" + tag);
      expect(g.write_response == e.write_response,
             "M_A/M_P write_response mismatch" + tag);
      expect(g.gpio_oe == e.gpio_oe, "M_A/M_P gpio_oe mismatch" + tag);
      expect(g.gpio_output == e.gpio_output, "M_A/M_P gpio_output mismatch" + tag);
    }
  }

  // Contract-level assertions on the scripted steps. Each scripted op at index
  // i is driven at cycle kResetCycles + i and its effect is visible in the
  // outputs recorded for that same cycle.
  void check_scripted_behaviour() {
    auto out_at = [this](int op_index) -> const GpioResponse& {
      return outs_[static_cast<std::size_t>(cycle_of_op(op_index))];
    };
    // 1: oe = 0xFF.
    expect(out_at(1).gpio_oe == 0xFF, "oe write did not reach gpio_oe");
    // 2: read OE returns 0xFF.
    expect(out_at(2).read_data == 0xFF, "read of OE did not return 0xFF");
    // 3: out = 0x0F.
    expect(out_at(3).gpio_output == 0x0F, "out write did not reach gpio_output");
    // 4: read OUT returns 0x0F.
    expect(out_at(4).read_data == 0x0F, "read of OUT did not return 0x0F");
    // 5: set mask.
    expect(out_at(5).gpio_output == 0xFF, "set mask did not OR into gpio_output");
    // 6: read OUT returns 0xFF.
    expect(out_at(6).read_data == 0xFF, "read of OUT after SET did not return 0xFF");
    // 7: clear mask.
    expect(out_at(7).gpio_output == 0xFC, "clear mask did not AND gpio_output");
    // 8: read OUT returns 0xFC.
    expect(out_at(8).read_data == 0xFC, "read of OUT after CLR did not return 0xFC");
    // 9/10: a byte-sized write is dropped.
    expect(out_at(10).gpio_oe == 0xFF, "byte-sized write was not dropped");
    // 11/12: an unaligned write is dropped.
    expect(out_at(12).gpio_output == 0xFC, "unaligned write was not dropped");
    // 13/14: the input register is read-only.
    expect(out_at(14).read_data == kInputPattern,
           "read of IN did not return gpio_input");
    // 15: an unmapped read holds the previous value.
    expect(out_at(15).read_data == out_at(14).read_data,
           "unmapped read did not hold read_data");
    // 16/17: CLR and SET read back as zero.
    expect(out_at(16).read_data == 0, "read of CLR did not return zero");
    expect(out_at(17).read_data == 0, "read of SET did not return zero");
    // 18/19/20: reset clears the registers.
    expect(out_at(18).gpio_oe == 0 && out_at(18).gpio_output == 0,
           "reset did not clear the GPIO registers");
    expect(out_at(20).read_data == 0, "read after reset did not return zero");
    // Responses follow the requests with a one-cycle latency.
    int read_responses = 0, write_responses = 0;
    for (const GpioResponse& o : outs_) {
      read_responses += o.read_response ? 1 : 0;
      write_responses += o.write_response ? 1 : 0;
    }
    expect(read_responses > 0 && write_responses > 0,
           "no bus responses were observed");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<GpioResponse> expected_;
  std::vector<GpioResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<GpioRequest> req{"req"};
  sc_core::sc_fifo_in<GpioResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    // oe = 0xFF, out = 0x0F, then SET 0xF0 and CLR 0x03.
    const std::uint64_t writes[][3] = {{A_OE, 0xFF, 0xF},
                                       {A_OUT, 0x0F, 0xF},
                                       {A_SET, 0xF0, 0xF},
                                       {A_CLR, 0x03, 0xF}};
    for (const auto& w : writes) {
      GpioRequest request;
      request.address = w[0];
      request.write_request = true;
      request.write_data = w[1];
      request.write_strobe = w[2];
      req.write(request);
      (void)rsp.read();
    }
    GpioRequest request;
    request.address = A_OUT;
    request.read_request = true;
    req.write(request);
    const GpioResponse got = rsp.read();
    if (got.read_data != 0xFC || got.gpio_oe != 0xFF || got.gpio_output != 0xFC) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper register sequence\n";
    }
    std::cout << "[sc] rvx_gpio M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<std::uint64_t> gpio_input{"gpio_input"};
  sc_core::sc_signal<std::uint64_t> read_data{"read_data"};
  sc_core::sc_signal<bool> read_response{"read_response"};
  sc_core::sc_signal<bool> write_response{"write_response"};
  sc_core::sc_signal<std::uint64_t> gpio_oe{"gpio_oe"};
  sc_core::sc_signal<std::uint64_t> gpio_output{"gpio_output"};

  ScClock clk{"clk"};
  clk.clk(clock);

  RvxGpioCycle<> dut{"dut"};
  dut.clock(clock);
  dut.reset(reset);
  dut.rw_address(rw_address);
  dut.read_request(read_request);
  dut.write_data(write_data);
  dut.write_strobe(write_strobe);
  dut.write_request(write_request);
  dut.gpio_input(gpio_input);
  dut.read_data(read_data);
  dut.read_response(read_response);
  dut.write_response(write_response);
  dut.gpio_oe(gpio_oe);
  dut.gpio_output(gpio_output);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clock(clock);
  driver.reset(reset);
  driver.rw_address(rw_address);
  driver.read_request(read_request);
  driver.write_data(write_data);
  driver.write_strobe(write_strobe);
  driver.write_request(write_request);
  driver.gpio_input(gpio_input);
  driver.read_data(read_data);
  driver.read_response(read_response);
  driver.write_response(write_response);
  driver.gpio_oe(gpio_oe);
  driver.gpio_output(gpio_output);

  sc_core::sc_fifo<GpioRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<GpioResponse> arch_rsp{"arch_rsp", 4};
  RvxGpioArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RVX_GPIO PAIR PASS\n"
                              : "[sc] RVX_GPIO PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
