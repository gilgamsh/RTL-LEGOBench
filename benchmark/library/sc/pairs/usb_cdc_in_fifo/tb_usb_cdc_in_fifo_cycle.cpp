// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_in_fifo companion pair (RTL module in_fifo).
//
//   1. drives M_P with a stimulus that is built on the fly so the app and SIE
//      handshakes are respected, then dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P cycle by cycle against the M_A queue contract view;
//   3. re-checks the architectural invariants: FIFO byte order, the full flag
//      after a fill burst, the empty flag after a drain, and reset clearing.
//
// Cycle convention: inputs are driven at a clk negedge, registers commit at the
// next posedge, outputs are sampled at the following negedge.
#include <systemc>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_in_fifo_arch.h"
#include "usb_cdc_in_fifo_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_in_fifo::InFifoArch;
using cbb_sc::usb_cdc_in_fifo::InFifoContractView;
using cbb_sc::usb_cdc_in_fifo::InFifoCycle;
using cbb_sc::usb_cdc_in_fifo::InFifoOut;
using cbb_sc::usb_cdc_in_fifo::Params;

namespace {

constexpr int kBitSamples = 4;
constexpr int kResetCycles = 3;
constexpr int kPushStart = 3;
constexpr int kPushEnd = 260;
constexpr int kResetPulseStart = 290;
constexpr int kResetPulseLen = 2;
constexpr int kMaxCycles = 330;

struct Stim {
  bool rst_n = false;
  bool gate = false;
  bool app_valid = false;
  std::uint64_t app_data = 0;
  bool in_req = false;
  bool in_ready = false;
  bool in_data_ack = false;
};

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

std::vector<std::uint64_t> build_bytes() {
  std::vector<std::uint64_t> bytes;
  for (int i = 0; i < 24; ++i) {
    bytes.push_back(0x40u + static_cast<unsigned>(i));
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
  sc_core::sc_out<bool> app_valid{"app_valid"};
  sc_core::sc_out<std::uint64_t> app_data{"app_data"};
  sc_core::sc_out<bool> in_req{"in_req"};
  sc_core::sc_out<bool> in_ready{"in_ready"};
  sc_core::sc_out<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_in<bool> in_valid{"in_valid"};
  sc_core::sc_in<bool> in_full{"in_full"};
  sc_core::sc_in<bool> in_empty{"in_empty"};
  sc_core::sc_in<bool> app_in_ready{"app_in_ready"};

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
    app_valid.write(s.app_valid);
    app_data.write(s.app_data);
    in_req.write(s.in_req);
    in_ready.write(s.in_ready);
    in_data_ack.write(s.in_data_ack);
  }

  InFifoOut read_out() {
    InFifoOut o;
    o.data = in_data.read() & Params::kDataMask;
    o.valid = in_valid.read();
    o.full = in_full.read();
    o.empty = in_empty.read();
    o.ready = app_in_ready.read();
    return o;
  }

  void run() {
    const std::vector<std::uint64_t> bytes = build_bytes();
    std::vector<Stim> stim;
    std::vector<InFifoOut> out;
    InFifoContractView oracle;
    std::size_t pi = 0;
    std::uint32_t rng = 0x1234ABCDu;

    Stim s0;
    stim.push_back(s0);
    drive(s0);

    for (int n = 1; n < kMaxCycles; ++n) {
      wait(clk.negedge_event());
      const InFifoOut o = read_out();  // post-edge of cycle n-1 == pre-edge of n
      out.push_back(o);

      Stim s;
      const bool in_reset_pulse = (n >= kResetPulseStart && n < kResetPulseStart + kResetPulseLen);
      s.rst_n = (n >= kResetCycles) && !in_reset_pulse;
      const bool is_gate = (n % kBitSamples == 0);
      s.gate = s.rst_n && is_gate;

      // ---- app side: push the scripted bytes while the window is open ----
      const bool app_valid = (pi < bytes.size()) && (n >= kPushStart) && (n < kPushEnd);
      s.app_valid = app_valid;
      s.app_data = app_valid ? bytes[pi] : 0;
      if (app_valid && o.ready) {
        ++pi;  // accepted at posedge n
      }

      // ---- SIE side: consume / ACK / retry on gate cycles ----
      // in_valid_o only rises once the SIE has pulsed in_ready (in_last_qq
      // catches up to in_last_q on an in_ready cycle), so the SIE must pulse on
      // its own schedule, exactly as the contract's "in_ready_i shall be high
      // only for one clk_gate_i multi-cycle period" usage implies.
      if (s.rst_n && is_gate) {
        const int g = n / kBitSamples;
        const bool has_data = oracle.presented_pending() > 0;
        if (g < 12) {
          // fill window: let the app fill the FIFO to capacity
        } else if (g <= 20 && has_data) {
          s.in_ready = true;  // early drain, no ACK
        } else if (g == 22) {
          s.in_ready = true;
          s.in_data_ack = true;  // confirm the sourced bytes
        } else if (g == 24 && has_data) {
          s.in_ready = true;
          s.in_req = true;  // retry: re-present the unacked bytes
        } else if (g > 26 && has_data) {
          s.in_ready = (lcg(rng) % 4u) != 0;
          if (s.in_ready) {
            const std::uint32_t r = lcg(rng) % 8u;
            if (r == 0) {
              s.in_data_ack = true;
            } else if (r == 1) {
              s.in_req = true;
            }
          }
        }
      }

      oracle.step(s.rst_n, s.gate, s.in_ready, s.in_req, s.in_data_ack, s.app_valid,
                  s.app_data);
      stim.push_back(s);
      drive(s);
    }
    wait(clk.negedge_event());
    out.push_back(read_out());

    dump(stim, out);
    check_contract_view(stim, out);
    check_architecture(stim, out, bytes);

    std::cout << "[sc] usb_cdc_in_fifo M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim, const std::vector<InFifoOut>& out) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " in_maxpacketsize=" << Params::kInMaxPacketSize
       << " use_app_clk=" << Params::kUseAppClk << " bit_samples=" << kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[96];
      std::snprintf(line, sizeof(line), "%d %d %d %02llx %d %d %d\n", s.rst_n ? 1 : 0,
                    s.gate ? 1 : 0, s.app_valid ? 1 : 0,
                    static_cast<unsigned long long>(s.app_data), s.in_req ? 1 : 0,
                    s.in_ready ? 1 : 0, s.in_data_ack ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << stim.size() << "\n";
    for (const InFifoOut& o : out) {
      char line[96];
      std::snprintf(line, sizeof(line), "%02llx %d %d %d %d\n",
                    static_cast<unsigned long long>(o.data), o.valid ? 1 : 0,
                    o.full ? 1 : 0, o.empty ? 1 : 0, o.ready ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<Stim>& stim, const std::vector<InFifoOut>& out) {
    InFifoContractView view;
    for (std::size_t k = 0; k < stim.size(); ++k) {
      const Stim& s = stim[k];
      const InFifoOut expected = view.step(s.rst_n, s.gate, s.in_ready, s.in_req,
                                           s.in_data_ack, s.app_valid, s.app_data);
      const InFifoOut& got = out[k];
      if (expected.valid != got.valid) {
        expect(false, "M_A/M_P in_valid mismatch at cycle " + std::to_string(k));
      }
      if (got.valid && expected.data != got.data) {
        expect(false, "M_A/M_P in_data mismatch at cycle " + std::to_string(k));
      }
      expect(expected.full == got.full,
             "M_A/M_P in_full mismatch at cycle " + std::to_string(k));
      expect(expected.empty == got.empty,
             "M_A/M_P in_empty mismatch at cycle " + std::to_string(k));
      expect(expected.ready == got.ready,
             "M_A/M_P app_in_ready mismatch at cycle " + std::to_string(k));
    }
  }

  // Independent architectural oracle: the app must have consumed the scripted
  // byte stream, and every byte the SIE sources must be the head of the FIFO
  // queue at that moment (so no loss, duplication or reordering).
  void check_architecture(const std::vector<Stim>& stim, const std::vector<InFifoOut>& out,
                          const std::vector<std::uint64_t>& bytes) {
    InFifoContractView oracle;
    std::vector<std::uint64_t> pushed;
    for (std::size_t k = 0; k < stim.size(); ++k) {
      const Stim& s = stim[k];
      const InFifoOut pre = (k == 0) ? InFifoOut{} : out[k - 1];
      if (k > 0 && s.app_valid && pre.ready) {
        pushed.push_back(s.app_data);  // the app handshake is not gated
      }
      if (k > 0 && s.gate && s.in_ready && !s.in_req && !s.in_data_ack && pre.valid) {
        expect(pre.data == oracle.presented_head(),
               "sourced byte is not the FIFO head at cycle " + std::to_string(k));
      }
      oracle.step(s.rst_n, s.gate, s.in_ready, s.in_req, s.in_data_ack, s.app_valid,
                  s.app_data);
    }
    expect(pushed.size() == bytes.size() && pushed == bytes,
           "app handshake did not consume the scripted byte stream");

    bool saw_full = false;
    bool saw_valid = false;
    for (const InFifoOut& o : out) {
      saw_full = saw_full || o.full;
      saw_valid = saw_valid || o.valid;
    }
    expect(saw_full, "in_full_o never asserted while filling the FIFO");
    expect(saw_valid, "in_valid_o never asserted while draining the FIFO");
    expect(out.back().empty, "in_empty_o low after draining and confirming the FIFO");
    expect(!out.back().valid, "in_valid_o high after draining the FIFO");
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
    const std::vector<std::uint64_t> stream = {0x11u, 0x22u, 0x33u, 0x44u, 0xABu, 0xCDu};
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
    std::cout << "[sc] usb_cdc_in_fifo M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> app_valid{"app_valid"};
  sc_core::sc_signal<std::uint64_t> app_data{"app_data"};
  sc_core::sc_signal<bool> in_req{"in_req"};
  sc_core::sc_signal<bool> in_ready{"in_ready"};
  sc_core::sc_signal<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_signal<std::uint64_t> in_data{"in_data"};
  sc_core::sc_signal<bool> in_valid{"in_valid"};
  sc_core::sc_signal<bool> in_full{"in_full"};
  sc_core::sc_signal<bool> in_empty{"in_empty"};
  sc_core::sc_signal<bool> app_in_ready{"app_in_ready"};

  ScClock clock{"clock"};
  clock.clk(clk);

  InFifoCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.clk_gate(gate);
  dut.app_in_data(app_data);
  dut.app_in_valid(app_valid);
  dut.app_in_ready(app_in_ready);
  dut.in_req(in_req);
  dut.in_ready(in_ready);
  dut.in_data_ack(in_data_ack);
  dut.in_empty(in_empty);
  dut.in_full(in_full);
  dut.in_data(in_data);
  dut.in_valid(in_valid);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.gate(gate);
  driver.app_valid(app_valid);
  driver.app_data(app_data);
  driver.in_req(in_req);
  driver.in_ready(in_ready);
  driver.in_data_ack(in_data_ack);
  driver.in_data(in_data);
  driver.in_valid(in_valid);
  driver.in_full(in_full);
  driver.in_empty(in_empty);
  driver.app_in_ready(app_in_ready);

  sc_core::sc_fifo<std::uint64_t> arch_req{"arch_req", 4};
  sc_core::sc_fifo<std::uint64_t> arch_rsp{"arch_rsp", 4};
  InFifoArch arch{"arch"};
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
  std::cout << (failures == 0 ? "[sc] USB_CDC_IN_FIFO PAIR PASS\n"
                              : "[sc] USB_CDC_IN_FIFO PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
