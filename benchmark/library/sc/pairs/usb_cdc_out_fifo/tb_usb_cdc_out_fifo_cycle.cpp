// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_out_fifo companion pair (RTL module out_fifo).
//
//   1. drives M_P with a stimulus built on the fly so the SIE write handshake,
//      the EOP commit and the app read handshake are respected, then dumps
//      build/stim.txt + build/sc_out.txt;
//   2. checks M_P cycle by cycle against the M_A two-queue contract view;
//   3. re-checks the architectural invariants: the app reads the EOP-confirmed
//      bytes in FIFO order, the NAK flag latches on a full FIFO, and the FIFO
//      ends empty.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_out_fifo_arch.h"
#include "usb_cdc_out_fifo_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_out_fifo::OutFifoArch;
using cbb_sc::usb_cdc_out_fifo::OutFifoContractView;
using cbb_sc::usb_cdc_out_fifo::OutFifoCycle;
using cbb_sc::usb_cdc_out_fifo::OutFifoOut;
using cbb_sc::usb_cdc_out_fifo::Params;

namespace {

constexpr int kBitSamples = 4;
constexpr int kResetCycles = 3;
constexpr int kResetPulseStart = 300;
constexpr int kResetPulseLen = 2;
constexpr int kMaxCycles = 340;

struct Stim {
  bool rst_n = false;
  bool gate = false;
  bool out_valid = false;
  std::uint64_t out_data = 0;
  bool out_err = false;
  bool out_ready = false;
  bool app_out_ready = false;
};

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

std::vector<std::uint64_t> build_bytes() {
  std::vector<std::uint64_t> bytes;
  for (int i = 0; i < 20; ++i) {
    bytes.push_back(0x80u + static_cast<unsigned>(i));
  }
  return bytes;
}

std::uint32_t lcg(std::uint32_t& state) {
  state = state * 1664525u + 1013904223u;
  return state;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> gate{"gate"};
  sc_core::sc_out<bool> out_valid{"out_valid"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};
  sc_core::sc_out<bool> out_err{"out_err"};
  sc_core::sc_out<bool> out_ready{"out_ready"};
  sc_core::sc_out<bool> app_out_ready{"app_out_ready"};
  sc_core::sc_in<std::uint64_t> app_out_data{"app_out_data"};
  sc_core::sc_in<bool> app_out_valid{"app_out_valid"};
  sc_core::sc_in<bool> out_empty{"out_empty"};
  sc_core::sc_in<bool> out_full{"out_full"};
  sc_core::sc_in<bool> out_nak{"out_nak"};

  std::string stim_path;
  std::string out_path;
  int failures = 0;
  DoneFlags* done = nullptr;
  sc_core::sc_event* done_event = nullptr;

  SC_HAS_PROCESS(CycleDriver);
  CycleDriver(sc_core::sc_module_name name, std::string stim, std::string out)
      : sc_core::sc_module(name), stim_path(std::move(stim)), out_path(std::move(out)) {
    SC_THREAD(run);
  }

 private:
  void drive(const Stim& s) {
    rst_n.write(s.rst_n);
    gate.write(s.gate);
    out_valid.write(s.out_valid);
    out_data.write(s.out_data);
    out_err.write(s.out_err);
    out_ready.write(s.out_ready);
    app_out_ready.write(s.app_out_ready);
  }

  OutFifoOut read_out() {
    OutFifoOut o;
    o.data = app_out_data.read() & Params::kDataMask;
    o.valid = app_out_valid.read();
    o.full = out_full.read();
    o.empty = out_empty.read();
    o.nak = out_nak.read();
    return o;
  }

  void run() {
    const std::vector<std::uint64_t> bytes = build_bytes();
    std::vector<Stim> stim;
    std::vector<OutFifoOut> out;
    std::size_t wi = 0;
    int burst_left = 10;
    std::uint32_t rng = 0x2468ACE0u;

    Stim s0;
    stim.push_back(s0);
    drive(s0);

    for (int n = 1; n < kMaxCycles; ++n) {
      wait(clk.negedge_event());
      const OutFifoOut o = read_out();  // pre-edge state at posedge n
      out.push_back(o);

      Stim s;
      const bool in_reset_pulse = (n >= kResetPulseStart && n < kResetPulseStart + kResetPulseLen);
      s.rst_n = (n >= kResetCycles) && !in_reset_pulse;
      const bool is_gate = (n % kBitSamples == 0);
      s.gate = s.rst_n && is_gate;
      const int g = n / kBitSamples;

      if (s.rst_n && is_gate) {
        if (burst_left > 0 && wi < bytes.size() && !o.nak) {
          // SIE presents a byte; each out_ready pulse commits one, and a byte
          // presented while the FIFO is full latches out_nak_o.
          s.out_valid = true;
          s.out_data = bytes[wi];
          s.out_ready = true;
          if (!o.full) {
            ++wi;
          }
          --burst_left;
        } else if (g > 0 && (g % 13) == 0) {
          s.out_err = true;  // abort the packet reception
          s.out_ready = true;
          burst_left = 10;
        } else {
          s.out_valid = false;  // EOP: commit (or roll back a NAKed write)
          s.out_ready = true;
          burst_left = 10;
        }
        // app side: consume a staged byte whenever one is available
        s.app_out_ready = (g >= 5) && (lcg(rng) % 2u) == 0 && o.valid;
      }

      stim.push_back(s);
      drive(s);
    }
    wait(clk.negedge_event());
    out.push_back(read_out());

    dump(stim, out);
    check_contract_view(stim, out);
    check_architecture(stim, out, bytes);

    std::cout << "[sc] usb_cdc_out_fifo M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim, const std::vector<OutFifoOut>& out) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " out_maxpacketsize=" << Params::kOutMaxPacketSize
       << " use_app_clk=" << Params::kUseAppClk << " bit_samples=" << kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[96];
      std::snprintf(line, sizeof(line), "%d %d %d %02llx %d %d %d\n", s.rst_n ? 1 : 0,
                    s.gate ? 1 : 0, s.out_valid ? 1 : 0,
                    static_cast<unsigned long long>(s.out_data), s.out_err ? 1 : 0,
                    s.out_ready ? 1 : 0, s.app_out_ready ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << stim.size() << "\n";
    for (const OutFifoOut& o : out) {
      char line[96];
      std::snprintf(line, sizeof(line), "%02llx %d %d %d %d\n",
                    static_cast<unsigned long long>(o.data), o.valid ? 1 : 0,
                    o.full ? 1 : 0, o.empty ? 1 : 0, o.nak ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim, const std::vector<OutFifoOut>& out) {
    OutFifoContractView view;
    for (std::size_t k = 0; k < stim.size(); ++k) {
      const Stim& s = stim[k];
      const OutFifoOut expected = view.step(s.rst_n, s.gate, s.out_valid, s.out_data,
                                            s.out_err, s.out_ready, s.app_out_ready);
      const OutFifoOut& got = out[k];
      if (expected.valid != got.valid) {
        expect(false, "M_A/M_P app_out_valid mismatch at cycle " + std::to_string(k));
      }
      if (got.valid && expected.data != got.data) {
        expect(false, "M_A/M_P app_out_data mismatch at cycle " + std::to_string(k));
      }
      expect(expected.full == got.full,
             "M_A/M_P out_full mismatch at cycle " + std::to_string(k));
      expect(expected.empty == got.empty,
             "M_A/M_P out_empty mismatch at cycle " + std::to_string(k));
      expect(expected.nak == got.nak,
             "M_A/M_P out_nak mismatch at cycle " + std::to_string(k));
    }
  }

  // Independent architectural oracle: the bytes the app consumes must be the
  // EOP-confirmed FIFO bytes, in order, and must come from the SIE stream.
  void check_architecture(const std::vector<Stim>& stim, const std::vector<OutFifoOut>& out,
                          const std::vector<std::uint64_t>& bytes) {
    OutFifoContractView oracle;
    std::vector<std::uint64_t> read_seq;      // bytes staged by the app side
    std::vector<std::uint64_t> consumed_seq;  // bytes handed to the application
    for (std::size_t k = 0; k < stim.size(); ++k) {
      const Stim& s = stim[k];
      const OutFifoOut pre = (k == 0) ? OutFifoOut{} : out[k - 1];
      if (k > 0 && s.gate && s.app_out_ready && pre.valid) {
        consumed_seq.push_back(pre.data);
      }
      if (k > 0 && s.gate && !oracle.confirmed_empty() &&
          (!pre.valid || (s.app_out_ready && pre.valid))) {
        read_seq.push_back(oracle.confirmed_front());
      }
      oracle.step(s.rst_n, s.gate, s.out_valid, s.out_data, s.out_err, s.out_ready,
                  s.app_out_ready);
    }
    expect(read_seq == consumed_seq,
           "the application did not consume the confirmed bytes in FIFO order");
    for (std::uint64_t b : consumed_seq) {
      expect(std::find(bytes.begin(), bytes.end(), b) != bytes.end(),
             "the application consumed a byte the SIE never wrote");
    }
    expect(!consumed_seq.empty(), "the application never consumed a byte");

    bool saw_nak = false;
    for (const OutFifoOut& o : out) {
      saw_nak = saw_nak || o.nak;
    }
    expect(saw_nak, "out_nak_o never latched while the FIFO was full");
    expect(out.back().empty, "out_empty_o low after the drain");
    expect(!out.back().valid, "app_out_valid_o high after the drain");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<std::uint64_t> req{"req"};
  sc_core::sc_fifo_in<std::uint64_t> rsp{"rsp"};
  int failures = 0;
  DoneFlags* done = nullptr;
  sc_core::sc_event* done_event = nullptr;

  SC_HAS_PROCESS(ArchCheck);
  explicit ArchCheck(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    wait(sc_core::sc_time(1, sc_core::SC_NS));
    const std::vector<std::uint64_t> stream = {0x31u, 0x32u, 0x33u, 0x34u, 0x35u, 0x36u};
    for (const std::uint64_t byte : stream) {
      req.write(byte);
    }
    for (const std::uint64_t byte : stream) {
      const std::uint64_t got = rsp.read();
      if (got != byte) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper lost FIFO order\n";
      }
    }
    std::cout << "[sc] usb_cdc_out_fifo M_A: " << failures << " failure(s)\n";
    done->arch = true;
    done_event->notify();
  }
};

SC_MODULE(Joiner) {
  SC_HAS_PROCESS(Joiner);
  Joiner(sc_core::sc_module_name name, const DoneFlags& flags, sc_core::sc_event& event)
      : sc_core::sc_module(name), flags_(flags), event_(event) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (!(flags_.driver && flags_.arch)) {
      wait(event_);
    }
    sc_core::sc_stop();
  }
  const DoneFlags& flags_;
  sc_core::sc_event& event_;
};

int sc_main(int, char**) {
  sc_core::sc_signal<bool> clk{"clk"};
  sc_core::sc_signal<bool> rst_n{"rst_n"};
  sc_core::sc_signal<bool> gate{"gate"};
  sc_core::sc_signal<bool> out_valid{"out_valid"};
  sc_core::sc_signal<std::uint64_t> out_data{"out_data"};
  sc_core::sc_signal<bool> out_err{"out_err"};
  sc_core::sc_signal<bool> out_ready{"out_ready"};
  sc_core::sc_signal<bool> app_out_ready{"app_out_ready"};
  sc_core::sc_signal<std::uint64_t> app_out_data{"app_out_data"};
  sc_core::sc_signal<bool> app_out_valid{"app_out_valid"};
  sc_core::sc_signal<bool> out_empty{"out_empty"};
  sc_core::sc_signal<bool> out_full{"out_full"};
  sc_core::sc_signal<bool> out_nak{"out_nak"};

  ScClock clock{"clock"};
  clock.clk(clk);

  OutFifoCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.clk_gate(gate);
  dut.out_data(out_data);
  dut.out_valid(out_valid);
  dut.out_err(out_err);
  dut.out_ready(out_ready);
  dut.out_empty(out_empty);
  dut.out_full(out_full);
  dut.out_nak(out_nak);
  dut.app_out_ready(app_out_ready);
  dut.app_out_data(app_out_data);
  dut.app_out_valid(app_out_valid);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.gate(gate);
  driver.out_valid(out_valid);
  driver.out_data(out_data);
  driver.out_err(out_err);
  driver.out_ready(out_ready);
  driver.app_out_ready(app_out_ready);
  driver.app_out_data(app_out_data);
  driver.app_out_valid(app_out_valid);
  driver.out_empty(out_empty);
  driver.out_full(out_full);
  driver.out_nak(out_nak);

  sc_core::sc_fifo<std::uint64_t> arch_req{"arch_req", 4};
  sc_core::sc_fifo<std::uint64_t> arch_rsp{"arch_rsp", 4};
  OutFifoArch arch{"arch"};
  arch.bytes(arch_req);
  arch.drained(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);
  arch_check.done = &done_flags;
  arch_check.done_event = &done_event;

  Joiner joiner{"joiner", done_flags, done_event};

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] USB_CDC_OUT_FIFO PAIR PASS\n"
                              : "[sc] USB_CDC_OUT_FIFO PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
