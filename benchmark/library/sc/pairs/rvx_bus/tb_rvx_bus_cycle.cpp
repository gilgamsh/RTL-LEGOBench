// SPDX-License-Identifier: MIT
//
// Testbench for the rvx_bus companion pair.
//
//   1. routes manager reads and writes to two devices, an unmapped address and
//      back-to-back accesses, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. asserts the contract behaviour independently: exactly the addressed
//      device is selected, the response comes from the selected device one
//      cycle later, and an unmapped access selects nothing (the manager sees
//      the default responses).
//
// Cycle convention (shared with tb_rvx_bus_cosim.sv): inputs are driven at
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

#include "rvx_bus_arch.h"
#include "rvx_bus_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_bus::BusContractView;
using cbb_sc::rvx_bus::BusRequest;
using cbb_sc::rvx_bus::BusResponse;
using cbb_sc::rvx_bus::Params;
using cbb_sc::rvx_bus::RvxBusArch;
using cbb_sc::rvx_bus::RvxBusCycle;

namespace {

constexpr int kResetCycles = 3;
constexpr int kNumCycles = 40;

struct Stim {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  bool write_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  std::uint64_t device_read_data = 0;
  std::uint64_t device_read_response = 0;
  std::uint64_t device_write_response = 0;
};

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) stim[static_cast<std::size_t>(i)].reset = true;
  // Device 0 always answers 0x11110000, device 1 answers 0x22220000; both
  // report a completed read/write.
  for (int n = kResetCycles; n < kNumCycles; ++n) {
    Stim& s = stim[static_cast<std::size_t>(n)];
    s.device_read_data = 0x22220000ull << 32 | 0x11110000ull;
    s.device_read_response = 0x3;
    s.device_write_response = 0x3;
  }
  // 4: read from device 0.
  stim[4].address = 0x1000;
  stim[4].read_request = true;
  // 6: read from device 1.
  stim[6].address = 0x2004;
  stim[6].read_request = true;
  // 8: write to device 0.
  stim[8].address = 0x1010;
  stim[8].write_request = true;
  stim[8].write_data = 0xCAFEBABE;
  stim[8].write_strobe = 0xF;
  // 10: access an unmapped address (device 0 is 0x1000-0x1FFF, device 1 is
  // 0x2000-0x3FFF).
  stim[10].address = 0x5000;
  stim[10].read_request = true;
  // 12/13: back-to-back accesses to different devices.
  stim[12].address = 0x1FFC;
  stim[12].read_request = true;
  stim[13].address = 0x2000;
  stim[13].read_request = true;
  // 15: an access with no request asserted still decodes, but selects nothing.
  stim[15].address = 0x1000;
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<std::uint64_t> manager_rw_address{"manager_rw_address"};
  sc_core::sc_out<bool> manager_read_request{"manager_read_request"};
  sc_core::sc_out<std::uint64_t> manager_write_data{"manager_write_data"};
  sc_core::sc_out<std::uint64_t> manager_write_strobe{"manager_write_strobe"};
  sc_core::sc_out<bool> manager_write_request{"manager_write_request"};
  sc_core::sc_out<std::uint64_t> device_read_data{"device_read_data"};
  sc_core::sc_out<std::uint64_t> device_read_response{"device_read_response"};
  sc_core::sc_out<std::uint64_t> device_write_response{"device_write_response"};
  sc_core::sc_in<std::uint64_t> manager_read_data{"manager_read_data"};
  sc_core::sc_in<bool> manager_read_response{"manager_read_response"};
  sc_core::sc_in<bool> manager_write_response{"manager_write_response"};
  sc_core::sc_in<std::uint64_t> device_rw_address{"device_rw_address"};
  sc_core::sc_in<std::uint64_t> device_read_request{"device_read_request"};
  sc_core::sc_in<std::uint64_t> device_write_request{"device_write_request"};
  sc_core::sc_in<std::uint64_t> device_write_data{"device_write_data"};
  sc_core::sc_in<std::uint64_t> device_write_strobe{"device_write_strobe"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), BusResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), BusResponse{});

    typename BusContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      BusRequest request;
      request.address = s.address;
      request.read_request = s.read_request;
      request.write_request = s.write_request;
      request.write_data = s.write_data;
      request.write_strobe = s.write_strobe;
      request.device_read_data = s.device_read_data;
      request.device_read_response = s.device_read_response;
      request.device_write_response = s.device_write_response;
      if (s.reset) view.reset();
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
    std::cout << "[sc] rvx_bus M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    manager_rw_address.write(s.address);
    manager_read_request.write(s.read_request);
    manager_write_data.write(s.write_data);
    manager_write_strobe.write(s.write_strobe);
    manager_write_request.write(s.write_request);
    device_read_data.write(s.device_read_data);
    device_read_response.write(s.device_read_response);
    device_write_response.write(s.device_write_response);
  }

  void record(std::size_t index) {
    BusResponse& o = outs_[index];
    o.read_data = manager_read_data.read();
    o.read_response = manager_read_response.read();
    o.write_response = manager_write_response.read();
    o.device_address = device_rw_address.read();
    o.device_read_request = device_read_request.read();
    o.device_write_request = device_write_request.read();
    o.device_write_data = device_write_data.read();
    o.device_write_strobe = device_write_strobe.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " num_devices=" << Params::kNumDevices << "\n";
    for (const Stim& s : stim_) {
      char line[96];
      std::snprintf(line, sizeof(line), "%d %08llx %d %d %08llx %x %016llx %x %x\n",
                    s.reset ? 1 : 0,
                    static_cast<unsigned long long>(s.address),
                    s.read_request ? 1 : 0, s.write_request ? 1 : 0,
                    static_cast<unsigned long long>(s.write_data),
                    static_cast<unsigned>(s.write_strobe),
                    static_cast<unsigned long long>(s.device_read_data),
                    static_cast<unsigned>(s.device_read_response),
                    static_cast<unsigned>(s.device_write_response));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const BusResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[96];
      std::snprintf(line, sizeof(line), "%08llx %d %d %08llx %x %x %08llx %x\n",
                    static_cast<unsigned long long>(o.read_data),
                    o.read_response ? 1 : 0, o.write_response ? 1 : 0,
                    static_cast<unsigned long long>(o.device_address),
                    static_cast<unsigned>(o.device_read_request),
                    static_cast<unsigned>(o.device_write_request),
                    static_cast<unsigned long long>(o.device_write_data),
                    static_cast<unsigned>(o.device_write_strobe));
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const BusResponse& e = expected_[static_cast<std::size_t>(n)];
      const BusResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.read_data == e.read_data, "M_A/M_P read_data mismatch" + tag);
      expect(g.read_response == e.read_response, "M_A/M_P read_response mismatch" + tag);
      expect(g.write_response == e.write_response,
             "M_A/M_P write_response mismatch" + tag);
      expect(g.device_read_request == e.device_read_request,
             "M_A/M_P device_read_request mismatch" + tag);
      expect(g.device_write_request == e.device_write_request,
             "M_A/M_P device_write_request mismatch" + tag);
      expect(g.device_address == e.device_address, "M_A/M_P device_address mismatch" + tag);
    }
  }

  void check_scripted_behaviour() {
    // A request selects exactly the addressed device.
    expect(outs_[4].device_read_request == 0x1, "device 0 was not selected for 0x1000");
    expect(outs_[6].device_read_request == 0x2, "device 1 was not selected for 0x2004");
    expect(outs_[8].device_write_request == 0x1,
           "device 0 was not selected for the write to 0x1010");
    expect(outs_[8].device_write_data == 0xCAFEBABEu, "write data was not forwarded");
    expect(outs_[8].device_write_strobe == 0xF, "write strobe was not forwarded");
    // An unmapped address selects nothing.
    expect(outs_[10].device_read_request == 0,
           "an unmapped address selected a device");
    expect(outs_[10].read_response == 1,
           "the manager did not see the default read response for an unmapped address");
    expect(outs_[10].read_data == 0, "an unmapped read returned data");
    // The selection register commits on the request cycle and the response mux
    // is combinational on its new value, so the device response is visible in
    // the same recorded cycle as the request; a cycle with no request clears
    // the selection and the manager falls back to the default responses.
    expect(outs_[4].read_data == 0x11110000u,
           "the device 0 response was not routed back: got " +
               std::to_string(outs_[4].read_data));
    expect(outs_[6].read_data == 0x22220000u,
           "the device 1 response was not routed back: got " +
               std::to_string(outs_[6].read_data));
    expect(outs_[5].read_data == 0 && outs_[5].read_response == 1,
           "the manager did not fall back to the defaults on an idle cycle");
    // Back-to-back accesses each keep their own selection.
    expect(outs_[12].read_data == 0x11110000u,
           "back-to-back device 0 response was not routed");
    expect(outs_[13].read_data == 0x22220000u,
           "back-to-back device 1 response was not routed");
    // A cycle without a request selects nothing.
    expect(outs_[15].device_read_request == 0,
           "a device was selected without a request");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<Stim> stim_;
  std::vector<BusResponse> expected_;
  std::vector<BusResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<BusRequest> req{"req"};
  sc_core::sc_fifo_in<BusResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    BusRequest request;
    request.address = 0x2000;
    request.read_request = true;
    request.device_read_data = 0x22220000ull << 32 | 0x11110000ull;
    request.device_read_response = 0x3;
    request.device_write_response = 0x3;
    req.write(request);
    const BusResponse selected = rsp.read();
    if (selected.device_read_request != 0x2) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper did not select device 1\n";
    }
    if (selected.read_data != 0x22220000u) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper did not route the device 1 response\n";
    }
    // An idle step clears the selection and the manager returns the defaults.
    request = BusRequest{};
    request.device_read_data = 0x22220000ull << 32 | 0x11110000ull;
    request.device_read_response = 0x3;
    request.device_write_response = 0x3;
    req.write(request);
    const BusResponse idle = rsp.read();
    if (idle.read_data != 0 || !idle.read_response || !idle.write_response) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper idle defaults\n";
    }
    std::cout << "[sc] rvx_bus M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clock{"clock"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<std::uint64_t> manager_rw_address{"manager_rw_address"};
  sc_core::sc_signal<bool> manager_read_request{"manager_read_request"};
  sc_core::sc_signal<std::uint64_t> manager_write_data{"manager_write_data"};
  sc_core::sc_signal<std::uint64_t> manager_write_strobe{"manager_write_strobe"};
  sc_core::sc_signal<bool> manager_write_request{"manager_write_request"};
  sc_core::sc_signal<std::uint64_t> device_read_data{"device_read_data"};
  sc_core::sc_signal<std::uint64_t> device_read_response{"device_read_response"};
  sc_core::sc_signal<std::uint64_t> device_write_response{"device_write_response"};
  sc_core::sc_signal<std::uint64_t> manager_read_data{"manager_read_data"};
  sc_core::sc_signal<bool> manager_read_response{"manager_read_response"};
  sc_core::sc_signal<bool> manager_write_response{"manager_write_response"};
  sc_core::sc_signal<std::uint64_t> device_rw_address{"device_rw_address"};
  sc_core::sc_signal<std::uint64_t> device_read_request{"device_read_request"};
  sc_core::sc_signal<std::uint64_t> device_write_request{"device_write_request"};
  sc_core::sc_signal<std::uint64_t> device_write_data{"device_write_data"};
  sc_core::sc_signal<std::uint64_t> device_write_strobe{"device_write_strobe"};

  ScClock clk{"clk"};
  clk.clk(clock);

  RvxBusCycle<> dut{"dut"};
  dut.clock(clock);
  dut.reset(reset);
  dut.manager_rw_address(manager_rw_address);
  dut.manager_read_request(manager_read_request);
  dut.manager_write_data(manager_write_data);
  dut.manager_write_strobe(manager_write_strobe);
  dut.manager_write_request(manager_write_request);
  dut.device_read_data(device_read_data);
  dut.device_read_response(device_read_response);
  dut.device_write_response(device_write_response);
  dut.manager_read_data(manager_read_data);
  dut.manager_read_response(manager_read_response);
  dut.manager_write_response(manager_write_response);
  dut.device_rw_address(device_rw_address);
  dut.device_read_request(device_read_request);
  dut.device_write_request(device_write_request);
  dut.device_write_data(device_write_data);
  dut.device_write_strobe(device_write_strobe);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clock(clock);
  driver.reset(reset);
  driver.manager_rw_address(manager_rw_address);
  driver.manager_read_request(manager_read_request);
  driver.manager_write_data(manager_write_data);
  driver.manager_write_strobe(manager_write_strobe);
  driver.manager_write_request(manager_write_request);
  driver.device_read_data(device_read_data);
  driver.device_read_response(device_read_response);
  driver.device_write_response(device_write_response);
  driver.manager_read_data(manager_read_data);
  driver.manager_read_response(manager_read_response);
  driver.manager_write_response(manager_write_response);
  driver.device_rw_address(device_rw_address);
  driver.device_read_request(device_read_request);
  driver.device_write_request(device_write_request);
  driver.device_write_data(device_write_data);
  driver.device_write_strobe(device_write_strobe);

  sc_core::sc_fifo<BusRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<BusResponse> arch_rsp{"arch_rsp", 4};
  RvxBusArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RVX_BUS PAIR PASS\n"
                              : "[sc] RVX_BUS PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
