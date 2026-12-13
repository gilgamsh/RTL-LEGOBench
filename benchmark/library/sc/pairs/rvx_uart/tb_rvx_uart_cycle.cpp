// SPDX-License-Identifier: MIT
//
// Testbench for the rvx_uart companion pair.
//
//   1. transmits a byte through WDATA and watches the 10-bit frame on uart_tx,
//      receives a byte on uart_rx and reads it back from RDATA, and exercises
//      the READY/RXSTATUS status registers, the interrupt and a reset;
//   2. checks M_P against the M_A contract view cycle by cycle;
//   3. asserts the contract behaviour independently: the transmitted frame is
//      start bit + data LSB first + stop bit, READY is low while the shifter is
//      busy, the received byte is the one driven on the line, and the interrupt
//      is raised and cleared.
//
// Cycle convention (shared with tb_rvx_uart_cosim.sv): inputs are driven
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

#include "rvx_uart_arch.h"
#include "rvx_uart_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::rvx_uart::Params;
using cbb_sc::rvx_uart::RvxUartArch;
using cbb_sc::rvx_uart::RvxUartCycle;
using cbb_sc::rvx_uart::UartContractView;
using cbb_sc::rvx_uart::UartRequest;
using cbb_sc::rvx_uart::UartResponse;

namespace {

constexpr int kResetCycles = 3;
constexpr int kTxByte = 0x5A;
constexpr int kRxByte = 0xA5;

// Timeline (cycles).
// The RTL holds every register for one extra cycle after reset is released,
// so the WDATA write has to come later than the last reset cycle.
constexpr int kTxWrite = 5;
constexpr int kTxReadyRead = 20;   // busy
constexpr int kTxDoneRead = 75;    // idle again
constexpr int kRxFrameStart = 80;  // first cycle with uart_rx low
constexpr int kRxBitCycles = 6;    // 5 counter steps plus the shift cycle
constexpr int kRxRdataRead = 140;
constexpr int kRxStatusRead = 145;
constexpr int kResetPulse = 148;
constexpr int kPostResetRead = 152;
constexpr int kNumCycles = 156;

struct Stim {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  bool write_request = false;
  bool uart_rx = true;
  bool irq_response = false;
};

std::vector<Stim> build_stimulus() {
  std::vector<Stim> stim(static_cast<std::size_t>(kNumCycles));
  for (int i = 0; i < kResetCycles; ++i) stim[static_cast<std::size_t>(i)].reset = true;

  stim[static_cast<std::size_t>(kTxWrite)].write_request = true;
  stim[static_cast<std::size_t>(kTxWrite)].address = Params::kRegWdata;
  stim[static_cast<std::size_t>(kTxWrite)].write_data = kTxByte;

  stim[static_cast<std::size_t>(kTxReadyRead)].read_request = true;
  stim[static_cast<std::size_t>(kTxReadyRead)].address = Params::kRegReady;
  stim[static_cast<std::size_t>(kTxDoneRead)].read_request = true;
  stim[static_cast<std::size_t>(kTxDoneRead)].address = Params::kRegReady;

  // Receive frame: start bit, eight data bits LSB first, then the line idles
  // high (the stop bit).
  for (int n = kRxFrameStart; n < kNumCycles; ++n) {
    stim[static_cast<std::size_t>(n)].uart_rx = true;
  }
  for (int n = kRxFrameStart; n < kRxFrameStart + kRxBitCycles; ++n) {
    stim[static_cast<std::size_t>(n)].uart_rx = false;  // start bit
  }
  for (int i = 0; i < 8; ++i) {
    const bool bit = ((kRxByte >> i) & 1) != 0;
    for (int j = 0; j < kRxBitCycles; ++j) {
      stim[static_cast<std::size_t>(kRxFrameStart + kRxBitCycles * (i + 1) + j)]
          .uart_rx = bit;
    }
  }

  stim[static_cast<std::size_t>(kRxRdataRead)].read_request = true;
  stim[static_cast<std::size_t>(kRxRdataRead)].address = Params::kRegRdata;
  stim[static_cast<std::size_t>(kRxStatusRead)].read_request = true;
  stim[static_cast<std::size_t>(kRxStatusRead)].address = Params::kRegRxstatus;

  for (int i = 0; i < 2; ++i) {
    stim[static_cast<std::size_t>(kResetPulse + i)].reset = true;
  }
  stim[static_cast<std::size_t>(kPostResetRead)].read_request = true;
  stim[static_cast<std::size_t>(kPostResetRead)].address = Params::kRegRxstatus;
  return stim;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_out<bool> reset{"reset"};
  sc_core::sc_out<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_out<bool> read_request{"read_request"};
  sc_core::sc_out<std::uint64_t> write_data{"write_data"};
  sc_core::sc_out<bool> write_request{"write_request"};
  sc_core::sc_out<bool> uart_rx{"uart_rx"};
  sc_core::sc_out<bool> uart_irq_response{"uart_irq_response"};
  sc_core::sc_in<std::uint64_t> read_data{"read_data"};
  sc_core::sc_in<bool> read_response{"read_response"};
  sc_core::sc_in<bool> write_response{"write_response"};
  sc_core::sc_in<bool> uart_tx{"uart_tx"};
  sc_core::sc_in<bool> uart_irq{"uart_irq"};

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
    expected_.assign(static_cast<std::size_t>(kNumCycles), UartResponse{});
    outs_.assign(static_cast<std::size_t>(kNumCycles), UartResponse{});

    typename UartContractView<>::StepView view;
    for (int n = 0; n < kNumCycles; ++n) {
      const Stim& s = stim_[static_cast<std::size_t>(n)];
      UartRequest request;
      request.reset = s.reset;
      request.address = s.address;
      request.read_request = s.read_request;
      request.write_data = s.write_data;
      request.write_request = s.write_request;
      request.uart_rx = s.uart_rx;
      request.irq_response = s.irq_response;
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
    std::cout << "[sc] rvx_uart M_P: " << failures << " failure(s)\n";
    sc_core::sc_stop();
  }

  void drive(const Stim& s) {
    reset.write(s.reset);
    rw_address.write(s.address);
    read_request.write(s.read_request);
    write_data.write(s.write_data);
    write_request.write(s.write_request);
    uart_rx.write(s.uart_rx);
    uart_irq_response.write(s.irq_response);
  }

  void record(std::size_t index) {
    UartResponse& o = outs_[index];
    o.read_data = read_data.read();
    o.read_response = read_response.read();
    o.write_response = write_response.read();
    o.uart_tx = uart_tx.read();
    o.uart_irq = uart_irq.read();
  }

  void dump() {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << kNumCycles << " cycles_per_baud=" << Params::kCyclesPerBaud
       << "\n";
    for (const Stim& s : stim_) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %02llx %d %02llx %d %d %d\n",
                    s.reset ? 1 : 0,
                    static_cast<unsigned long long>(s.address),
                    s.read_request ? 1 : 0,
                    static_cast<unsigned long long>(s.write_data),
                    s.write_request ? 1 : 0, s.uart_rx ? 1 : 0,
                    s.irq_response ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << kNumCycles << "\n";
    for (int n = 0; n < kNumCycles; ++n) {
      const UartResponse& o = outs_[static_cast<std::size_t>(n)];
      char line[64];
      std::snprintf(line, sizeof(line), "%08llx %d %d %d %d\n",
                    static_cast<unsigned long long>(o.read_data),
                    o.read_response ? 1 : 0, o.write_response ? 1 : 0,
                    o.uart_tx ? 1 : 0, o.uart_irq ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view() {
    for (int n = 0; n < kNumCycles; ++n) {
      const UartResponse& e = expected_[static_cast<std::size_t>(n)];
      const UartResponse& g = outs_[static_cast<std::size_t>(n)];
      const std::string tag = " at cycle " + std::to_string(n);
      expect(g.read_data == e.read_data, "M_A/M_P read_data mismatch" + tag);
      expect(g.read_response == e.read_response, "M_A/M_P read_response mismatch" + tag);
      expect(g.write_response == e.write_response,
             "M_A/M_P write_response mismatch" + tag);
      expect(g.uart_tx == e.uart_tx, "M_A/M_P uart_tx mismatch" + tag);
      expect(g.uart_irq == e.uart_irq, "M_A/M_P uart_irq mismatch" + tag);
    }
  }

  void check_scripted_behaviour() {
    // The transmitted frame: start bit, eight data bits LSB first, stop bit.
    // Each bit occupies kRxBitCycles cycles starting at the write cycle + 1.
    const int expected_bits[10] = {
        0, (kTxByte >> 0) & 1, (kTxByte >> 1) & 1, (kTxByte >> 2) & 1,
        (kTxByte >> 3) & 1, (kTxByte >> 4) & 1, (kTxByte >> 5) & 1,
        (kTxByte >> 6) & 1, (kTxByte >> 7) & 1, 1};
    for (int k = 0; k < 10; ++k) {
      const int sample = kTxWrite + kRxBitCycles * k + 3;
      const bool got = outs_[static_cast<std::size_t>(sample)].uart_tx;
      expect(got == (expected_bits[k] != 0),
             "uart_tx frame bit " + std::to_string(k) + " mismatch at cycle " +
                 std::to_string(sample));
    }
    // READY is low while the shifter is busy and high once it is idle.
    expect(outs_[static_cast<std::size_t>(kTxReadyRead)].read_data == 0,
           "READY was high while the transmitter was busy");
    expect(outs_[static_cast<std::size_t>(kTxDoneRead)].read_data == 1,
           "READY was low after the transmitter finished");
    // The received byte comes back through RDATA and the interrupt clears.
    expect(outs_[static_cast<std::size_t>(kRxRdataRead)].read_data ==
               static_cast<std::uint64_t>(kRxByte),
           "RDATA did not return the received byte: got " +
               std::to_string(outs_[static_cast<std::size_t>(kRxRdataRead)].read_data));
    expect(outs_[static_cast<std::size_t>(kRxStatusRead)].read_data == 0,
           "RXSTATUS still reported the interrupt after the RDATA read");
    // The interrupt was raised at some point during the frame.
    bool saw_irq = false;
    for (int n = kRxFrameStart; n < kRxRdataRead; ++n) {
      saw_irq = saw_irq || outs_[static_cast<std::size_t>(n)].uart_irq;
    }
    expect(saw_irq, "uart_irq was never raised for the received frame");
    // Reset clears the status register.
    expect(outs_[static_cast<std::size_t>(kPostResetRead)].read_data == 0,
           "RXSTATUS was not cleared by reset");
    int responses = 0;
    for (const UartResponse& o : outs_) {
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
  std::vector<UartResponse> expected_;
  std::vector<UartResponse> outs_;
};

// Exercises the M_A wrapper end to end so the pair is not just header-only.
SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<UartRequest> req{"req"};
  sc_core::sc_fifo_in<UartResponse> rsp{"rsp"};
  int failures = 0;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    // Transmit a byte and check the frame on the contract view.
    UartRequest request;
    request.address = Params::kRegWdata;
    request.write_request = true;
    request.write_data = kTxByte;
    req.write(request);
    (void)rsp.read();
    int frame[10] = {0};
    int n = 0;
    for (int i = 0; i < 70 && n < 10; ++i) {
      request = UartRequest{};
      req.write(request);
      const UartResponse got = rsp.read();
      // A transmitted bit occupies kRxBitCycles steps (the counter steps plus
      // the shift cycle); sample in the middle of each window.
      if (i % kRxBitCycles == 3) {
        frame[n++] = got.uart_tx ? 1 : 0;
      }
    }
    const int expected[10] = {0, (kTxByte >> 0) & 1, (kTxByte >> 1) & 1,
                              (kTxByte >> 2) & 1, (kTxByte >> 3) & 1,
                              (kTxByte >> 4) & 1, (kTxByte >> 5) & 1,
                              (kTxByte >> 6) & 1, (kTxByte >> 7) & 1, 1};
    for (int i = 0; i < 10; ++i) {
      if (frame[i] != expected[i]) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper frame bit " << i << "\n";
        break;
      }
    }
    std::cout << "[sc] rvx_uart M_A: " << failures << " failure(s)\n";
  }
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clock{"clock"};
  sc_core::sc_signal<bool> reset{"reset"};
  sc_core::sc_signal<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_signal<bool> read_request{"read_request"};
  sc_core::sc_signal<std::uint64_t> write_data{"write_data"};
  sc_core::sc_signal<bool> write_request{"write_request"};
  sc_core::sc_signal<bool> uart_rx{"uart_rx"};
  sc_core::sc_signal<bool> uart_irq_response{"uart_irq_response"};
  sc_core::sc_signal<std::uint64_t> read_data{"read_data"};
  sc_core::sc_signal<bool> read_response{"read_response"};
  sc_core::sc_signal<bool> write_response{"write_response"};
  sc_core::sc_signal<bool> uart_tx{"uart_tx"};
  sc_core::sc_signal<bool> uart_irq{"uart_irq"};

  ScClock clk{"clk"};
  clk.clk(clock);

  RvxUartCycle<> dut{"dut"};
  dut.clock(clock);
  dut.reset(reset);
  dut.rw_address(rw_address);
  dut.read_request(read_request);
  dut.write_data(write_data);
  dut.write_request(write_request);
  dut.uart_rx(uart_rx);
  dut.uart_irq_response(uart_irq_response);
  dut.read_data(read_data);
  dut.read_response(read_response);
  dut.write_response(write_response);
  dut.uart_tx(uart_tx);
  dut.uart_irq(uart_irq);

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.clock(clock);
  driver.reset(reset);
  driver.rw_address(rw_address);
  driver.read_request(read_request);
  driver.write_data(write_data);
  driver.write_request(write_request);
  driver.uart_rx(uart_rx);
  driver.uart_irq_response(uart_irq_response);
  driver.read_data(read_data);
  driver.read_response(read_response);
  driver.write_response(write_response);
  driver.uart_tx(uart_tx);
  driver.uart_irq(uart_irq);

  sc_core::sc_fifo<UartRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<UartResponse> arch_rsp{"arch_rsp", 4};
  RvxUartArch<> arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] RVX_UART PAIR PASS\n"
                              : "[sc] RVX_UART PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
