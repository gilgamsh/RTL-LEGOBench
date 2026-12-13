// SPDX-License-Identifier: MIT
//
// Testbench for the rvx_ram companion pair.
//
//   1. drives a scripted bus sequence (word/byte/half writes, reads, an
//      out-of-range address, a zero strobe, back-to-back write-then-read and a
//      mid-stream reset) into the M_P companion, writing build/stim.txt +
//      build/sc_out.txt;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. checks the contract independently with a sparse byte-addressed memory
//      model: strobed writes land where they should, reads return the stored
//      word, out-of-range accesses are ignored and reset clears the responses.
//
// Cycle convention (shared with tb_rvx_ram_cosim.sv): inputs are driven at
// a clk negedge, registers commit at the next posedge, outputs are recorded at
// the following negedge. record(k) therefore holds the outputs produced from
// the inputs driven at cycle k.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "rvx_ram_arch.h"
#include "rvx_ram_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_ram::Params;
using cbb_sc::rvx_ram::RamContractView;
using cbb_sc::rvx_ram::RamRequest;
using cbb_sc::rvx_ram::RamResponse;
using cbb_sc::rvx_ram::RvxRamArch;
using cbb_sc::rvx_ram::RvxRamCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kDrain = 3;

struct Stim {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
};

struct Op {
  enum Kind { kIdle, kRead, kWrite, kReset } kind;
  std::uint64_t address;
  std::uint64_t data;
  std::uint64_t strobe;
};

// Scripted bus traffic, each entry lasting one cycle.
const std::vector<Op>& script() {
  static const std::vector<Op> ops = {
      {Op::kIdle, 0, 0, 0},
      {Op::kWrite, 0x10, 0xDEADBEEFu, 0xF},   // word write
      {Op::kRead, 0x10, 0, 0},
      {Op::kWrite, 0x14, 0x000000AAu, 0x1},   // byte 0 only
      {Op::kRead, 0x14, 0, 0},
      {Op::kWrite, 0x18, 0x0000BEEFu, 0x3},   // bytes 0..1
      {Op::kRead, 0x18, 0, 0},
      {Op::kWrite, 0x1C, 0xCC000000u, 0x8},   // byte 3 only
      {Op::kRead, 0x1C, 0, 0},
      {Op::kWrite, 0x20, 0xFFFFFFFFu, 0x0},   // zero strobe: no effect
      {Op::kRead, 0x20, 0, 0},
      {Op::kRead, 0x9000, 0, 0},              // out of range
      {Op::kWrite, 0x9000, 0x12345678u, 0xF}, // out of range: dropped
      {Op::kRead, 0x9000, 0, 0},
      {Op::kRead, 0x10, 0, 0},                // the word write survived
      {Op::kWrite, 0x24, 0x11223344u, 0xF},
      {Op::kRead, 0x24, 0, 0},                // back-to-back read
      {Op::kIdle, 0x24, 0, 0},                // address tracking without a read
      {Op::kReset, 0, 0, 0},
      {Op::kReset, 0, 0, 0},
      {Op::kIdle, 0x10, 0, 0},
      {Op::kRead, 0x10, 0, 0},                // memory survives the reset
  };
  return ops;
}

constexpr int kNumCycles = kResetCycles + 22 + kDrain;

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) stim[static_cast<std::size_t>(i)].reset = true;
  int cycle = kResetCycles;
  for (const Op& op : script()) {
    Stim s;
    s.address = op.address;
    switch (op.kind) {
      case Op::kIdle: break;
      case Op::kRead: s.read_request = true; break;
      case Op::kWrite:
        s.write_request = true;
        s.write_data = op.data;
        s.write_strobe = op.strobe;
        break;
      case Op::kReset: s.reset = true; break;
    }
    stim[static_cast<std::size_t>(cycle++)] = s;
  }
  return stim;
}

// Sparse byte-addressed memory, used as the independent contract oracle.
class SparseMemory {
 public:
  std::uint64_t read(std::uint64_t address) const {
    std::uint64_t word = 0;
    for (int b = 0; b < 4; ++b) {
      const auto it = bytes_.find(address + static_cast<std::uint64_t>(b));
      const std::uint64_t byte = (it == bytes_.end()) ? 0 : it->second;
      word |= byte << (8 * b);
    }
    return word;
  }
  void write(std::uint64_t address, std::uint64_t data, std::uint64_t strobe) {
    for (int b = 0; b < 4; ++b) {
      if ((strobe >> b) & 1u) {
        bytes_[address + static_cast<std::uint64_t>(b)] =
            (data >> (8 * b)) & 0xFFu;
      }
    }
  }

 private:
  std::map<std::uint64_t, std::uint64_t> bytes_;
};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), RamResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), RamResponse{});

    typename RamContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      RamRequest request;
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
    check_contract_independent();
    std::cout << "[sc] rvx_ram M_P: " << failures << " failure(s)\n";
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
    RamResponse& o = outs_[index];
    o.read_data = read_data.read();
    o.read_response = read_response.read();
    o.write_response = write_response.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " memory_size=" << Params::kMemorySize
       << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %08llx %d %08llx %x %d\n",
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
      const RamResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%08llx %d %d\n",
                    static_cast<unsigned long long>(o.read_data),
                    o.read_response ? 1 : 0, o.write_response ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const RamResponse& e = expected_[static_cast<std::size_t>(n)];
      const RamResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.read_data == e.read_data, "M_A/M_P read_data mismatch" + tag);
      expect(g.read_response == e.read_response, "M_A/M_P read_response mismatch" + tag);
      expect(g.write_response == e.write_response,
             "M_A/M_P write_response mismatch" + tag);
    }
  }

  // Independent contract oracle: a sparse byte-addressed memory driven by the
  // same stimulus, plus the protocol invariants.
  void check_contract_independent() {
    SparseMemory mem;
    bool reset_delayed = false;
    int read_responses = 0;
    int write_responses = 0;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      const RamResponse& got = outs_[static_cast<std::size_t>(n)];
      const bool reset_internal = s.reset || reset_delayed;
      reset_delayed = s.reset;
      const bool invalid = Params::invalid_address(s.address);
      const std::string tag = " at cycle " + std::to_string(n);
      if (reset_internal) {
        expect(got.read_data == 0, "reset did not clear read_data" + tag);
        expect(!got.read_response, "reset did not clear read_response" + tag);
        expect(!got.write_response, "reset did not clear write_response" + tag);
        continue;
      }
      const std::uint64_t want_read = invalid ? 0 : mem.read(s.address & 0xFFFFFFFFull);
      expect(got.read_data == want_read,
             "read_data mismatch against the byte model" + tag + ": got=" +
                 std::to_string(got.read_data) + " want=" + std::to_string(want_read));
      expect(got.read_response == s.read_request, "read_response not a 1-cycle pulse" + tag);
      expect(got.write_response == s.write_request,
             "write_response not a 1-cycle pulse" + tag);
      read_responses += got.read_response ? 1 : 0;
      write_responses += got.write_response ? 1 : 0;
      if (s.write_request && !invalid) {
        mem.write(s.address & 0xFFFFFFFFull, s.write_data, s.write_strobe);
      }
    }
    expect(read_responses > 0, "no read_response was ever observed");
    expect(write_responses > 0, "no write_response was ever observed");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<RamResponse> expected_;
  std::vector<RamResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<RamRequest> req{"req"};
  sc_core::sc_fifo_in<RamResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    RamRequest request;
    request.reset = true;
    req.write(request);
    (void)rsp.read();
    // The RTL holds every register for one extra cycle after reset is
    // released, so this idle step absorbs the delayed reset.
    request = RamRequest{};
    req.write(request);
    (void)rsp.read();
    // Write 0xCAFEBABE, then read it back.
    request = RamRequest{};
    request.address = 0x40;
    request.write_request = true;
    request.write_data = 0xCAFEBABEu;
    request.write_strobe = 0xF;
    req.write(request);
    (void)rsp.read();
    request = RamRequest{};
    request.address = 0x40;
    request.read_request = true;
    req.write(request);
    const RamResponse read_back = rsp.read();
    if (read_back.read_data != 0xCAFEBABEu) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper read-back\n";
    }
    // Out-of-range read returns zero.
    request = RamRequest{};
    request.address = 0x9000;
    request.read_request = true;
    req.write(request);
    const RamResponse oob = rsp.read();
    if (oob.read_data != 0) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper out-of-range read\n";
    }
    std::cout << "[sc] rvx_ram M_A: " << failures << " failure(s)\n";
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

  ScClock clk{"clk"};
  clk.clk(clock);

  RvxRamCycle<> dut{"dut"};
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

  sc_core::sc_fifo<RamRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<RamResponse> arch_rsp{"arch_rsp", 4};
  RvxRamArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RVX_RAM PAIR PASS\n"
                              : "[sc] RVX_RAM PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
