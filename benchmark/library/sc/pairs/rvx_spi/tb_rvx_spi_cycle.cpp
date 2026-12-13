// SPDX-License-Identifier: MIT
//
// Testbench for the rvx_spi companion pair.
//
//   1. configures the master (CPOL/CPHA/divider/chip select), transmits a byte
//      twice (once with poci high, once low), reads BUSY/RDATA and exercises a
//      reset, writing build/stim.txt + build/sc_out.txt;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. asserts the contract behaviour independently: chip select is asserted
//      for the selected device, BUSY is high only while a transfer runs, the
//      byte is shifted out MSB first on the SCLK rising edges, and the receive
//      shifter captures poci on those same edges.
//
// Cycle convention (shared with tb_rvx_spi_cosim.sv): inputs are driven at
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

#include "rvx_spi_arch.h"
#include "rvx_spi_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_spi::Params;
using cbb_sc::rvx_spi::RvxSpiArch;
using cbb_sc::rvx_spi::RvxSpiCycle;
using cbb_sc::rvx_spi::SpiContractView;
using cbb_sc::rvx_spi::SpiRequest;
using cbb_sc::rvx_spi::SpiResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kTxByte = 0x5A;
constexpr int kNumCycles = 70;

struct Stim {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
  bool poci = true;
};

void write_op(std::vector<Stim>& stim, int cycle, std::uint64_t address,
              std::uint64_t data) {
  stim[static_cast<std::size_t>(cycle)].write_request = true;
  stim[static_cast<std::size_t>(cycle)].address = address;
  stim[static_cast<std::size_t>(cycle)].write_data = data;
  stim[static_cast<std::size_t>(cycle)].write_strobe = 0xF;
}

void read_op(std::vector<Stim>& stim, int cycle, std::uint64_t address) {
  stim[static_cast<std::size_t>(cycle)].read_request = true;
  stim[static_cast<std::size_t>(cycle)].address = address;
}

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) stim[static_cast<std::size_t>(i)].reset = true;
  write_op(stim, 4, Params::kRegCpol, 0);
  write_op(stim, 5, Params::kRegCpha, 0);
  write_op(stim, 6, Params::kRegClockConf, 0);
  write_op(stim, 7, Params::kRegChipSelect, 0x00);
  write_op(stim, 9, Params::kRegWdata, kTxByte);
  read_op(stim, 23, Params::kRegBusy);   // during the transfer
  read_op(stim, 35, Params::kRegBusy);   // after the transfer
  read_op(stim, 36, Params::kRegRdata);
  write_op(stim, 37, Params::kRegChipSelect, 0xFF);
  write_op(stim, 39, Params::kRegChipSelect, 0x00);
  write_op(stim, 40, Params::kRegWdata, kTxByte);
  read_op(stim, 59, Params::kRegRdata);
  for (int i = 61; i < 63; ++i) stim[static_cast<std::size_t>(i)].reset = true;
  read_op(stim, 65, Params::kRegRdata);
  // poci is high for the first transfer and low for the second.
  for (int n = 40; n < kNumCycles; ++n) stim[static_cast<std::size_t>(n)].poci = false;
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
  sc_core::sc_out<bool> poci{"poci"};
  sc_core::sc_in<std::uint64_t> read_data{"read_data"};
  sc_core::sc_in<bool> read_response{"read_response"};
  sc_core::sc_in<bool> write_response{"write_response"};
  sc_core::sc_in<bool> sclk{"sclk"};
  sc_core::sc_in<bool> pico{"pico"};
  sc_core::sc_in<std::uint64_t> cs{"cs"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), SpiResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), SpiResponse{});

    typename SpiContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      SpiRequest request;
      request.reset = s.reset;
      request.address = s.address;
      request.read_request = s.read_request;
      request.write_data = s.write_data;
      request.write_strobe = s.write_strobe;
      request.write_request = s.write_request;
      request.poci = s.poci;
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
    std::cout << "[sc] rvx_spi M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    rw_address.write(s.address);
    read_request.write(s.read_request);
    write_data.write(s.write_data);
    write_strobe.write(s.write_strobe);
    write_request.write(s.write_request);
    poci.write(s.poci);
  }

  void record(std::size_t index) {
    SpiResponse& o = outs_[index];
    o.read_data = read_data.read();
    o.read_response = read_response.read();
    o.write_response = write_response.read();
    o.sclk = sclk.read();
    o.pico = pico.read();
    o.cs = cs.read();
    // BUSY is only exposed through the register map in this RTL, so the model
    // comparison covers it via read_data.
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " num_cs=" << Params::kNumChipSelect << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %02llx %d %02llx %x %d %d\n",
                    s.reset ? 1 : 0,
                    static_cast<unsigned long long>(s.address),
                    s.read_request ? 1 : 0,
                    static_cast<unsigned long long>(s.write_data),
                    static_cast<unsigned>(s.write_strobe),
                    s.write_request ? 1 : 0, s.poci ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const SpiResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%08llx %d %d %d %d %x\n",
                    static_cast<unsigned long long>(o.read_data),
                    o.read_response ? 1 : 0, o.write_response ? 1 : 0,
                    o.sclk ? 1 : 0, o.pico ? 1 : 0,
                    static_cast<unsigned>(o.cs));
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const SpiResponse& e = expected_[static_cast<std::size_t>(n)];
      const SpiResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.read_data == e.read_data, "M_A/M_P read_data mismatch" + tag);
      expect(g.read_response == e.read_response, "M_A/M_P read_response mismatch" + tag);
      expect(g.write_response == e.write_response,
             "M_A/M_P write_response mismatch" + tag);
      expect(g.sclk == e.sclk, "M_A/M_P sclk mismatch" + tag);
      expect(g.pico == e.pico, "M_A/M_P pico mismatch" + tag);
      expect(g.cs == e.cs, "M_A/M_P cs mismatch" + tag);
    }
  }

  void check_scripted_behaviour() {
    // Chip select is asserted for device 0 after the CHIP_SELECT write and
    // released by the 0xFF write.
    expect(outs_[8].cs == 0, "chip select was not asserted for device 0");
    expect(outs_[38].cs == 1, "chip select was not released by 0xFF");
    // BUSY is high during the transfer and low afterwards.
    expect(outs_[23].read_data == 1, "BUSY was low during the transfer");
    expect(outs_[35].read_data == 0, "BUSY was high after the transfer");
    // The byte goes out MSB first on the SCLK rising edges.
    std::vector<bool> pico_bits;
    std::vector<int> rising_edges;
    for (int n = 1; n < kNumCycles && rising_edges.size() < 8; ++n) {
      if (outs_[static_cast<std::size_t>(n)].sclk &&
          !outs_[static_cast<std::size_t>(n - 1)].sclk) {
        rising_edges.push_back(n);
        pico_bits.push_back(outs_[static_cast<std::size_t>(n)].pico);
      }
    }
    expect(rising_edges.size() == 8,
           "expected 8 SCLK rising edges, got " + std::to_string(rising_edges.size()));
    for (std::size_t i = 0; i < pico_bits.size() && i < 8; ++i) {
      const bool want = ((kTxByte >> (7 - static_cast<int>(i))) & 1) != 0;
      expect(pico_bits[i] == want,
             "pico bit " + std::to_string(i) + " mismatch (MSB-first expected)");
    }
    // The receive shifter captures poci on those edges: high for the first
    // transfer, low for the second.
    expect(outs_[36].read_data == 0xFF,
           "RDATA did not return 0xFF with poci high: got " +
               std::to_string(outs_[36].read_data));
    expect(outs_[59].read_data == 0x00,
           "RDATA did not return 0x00 with poci low: got " +
               std::to_string(outs_[59].read_data));
    // Reset clears the receive register.
    expect(outs_[65].read_data == 0x00, "reset did not clear RDATA");
    int responses = 0;
    for (const SpiResponse& o : outs_) {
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
  std::vector<SpiResponse> expected_;
  std::vector<SpiResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<SpiRequest> req{"req"};
  sc_core::sc_fifo_in<SpiResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    auto step = [this](const SpiRequest& r) {
      req.write(r);
      return rsp.read();
    };
    SpiRequest r;
    r.address = Params::kRegChipSelect;
    r.write_request = true;
    r.write_strobe = 0xF;
    r.write_data = 0;
    (void)step(r);
    r = SpiRequest{};
    r.address = Params::kRegWdata;
    r.write_request = true;
    r.write_strobe = 0xF;
    r.write_data = kTxByte;
    (void)step(r);
    // Run the transfer, then read BUSY and RDATA.
    for (int i = 0; i < 20; ++i) {
      r = SpiRequest{};
      r.poci = true;
      (void)step(r);
    }
    r = SpiRequest{};
    r.address = Params::kRegBusy;
    r.read_request = true;
    if (step(r).read_data != 0) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper BUSY still set\n";
    }
    r = SpiRequest{};
    r.address = Params::kRegRdata;
    r.read_request = true;
    if (step(r).read_data != 0xFF) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper RDATA\n";
    }
    std::cout << "[sc] rvx_spi M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> poci{"poci"};
  sc_core::sc_signal<std::uint64_t> read_data{"read_data"};
  sc_core::sc_signal<bool> read_response{"read_response"};
  sc_core::sc_signal<bool> write_response{"write_response"};
  sc_core::sc_signal<bool> sclk{"sclk"};
  sc_core::sc_signal<bool> pico{"pico"};
  sc_core::sc_signal<std::uint64_t> cs{"cs"};

  ScClock clk{"clk"};
  clk.clk(clock);

  RvxSpiCycle<> dut{"dut"};
  dut.clock(clock);
  dut.reset(reset);
  dut.rw_address(rw_address);
  dut.read_request(read_request);
  dut.write_data(write_data);
  dut.write_strobe(write_strobe);
  dut.write_request(write_request);
  dut.poci(poci);
  dut.read_data(read_data);
  dut.read_response(read_response);
  dut.write_response(write_response);
  dut.sclk(sclk);
  dut.pico(pico);
  dut.cs(cs);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clock(clock);
  driver.reset(reset);
  driver.rw_address(rw_address);
  driver.read_request(read_request);
  driver.write_data(write_data);
  driver.write_strobe(write_strobe);
  driver.write_request(write_request);
  driver.poci(poci);
  driver.read_data(read_data);
  driver.read_response(read_response);
  driver.write_response(write_response);
  driver.sclk(sclk);
  driver.pico(pico);
  driver.cs(cs);

  sc_core::sc_fifo<SpiRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<SpiResponse> arch_rsp{"arch_rsp", 4};
  RvxSpiArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RVX_SPI PAIR PASS\n"
                              : "[sc] RVX_SPI PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
