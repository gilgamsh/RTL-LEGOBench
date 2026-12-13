// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_bulk_endp companion pair (RTL module bulk_endp).
//
//   1. drives M_P on both the application and the SIE sides of both FIFOs,
//      then dumps build/stim.txt + build/sc_out.txt;
//   2. checks M_P cycle by cycle against the composed M_A contract view;
//   3. re-checks the architectural invariants of the endpoint: the IN bytes are
//      sourced in order, the OUT bytes are confirmed and read in order, the NAK
//      flag latches, and bus_reset_i clears both FIFOs.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_bulk_endp_arch.h"
#include "usb_cdc_bulk_endp_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_bulk_endp::BulkEndpArch;
using cbb_sc::usb_cdc_bulk_endp::BulkEndpContractView;
using cbb_sc::usb_cdc_bulk_endp::BulkEndpCycle;
using cbb_sc::usb_cdc_bulk_endp::BulkEndpOut;
using cbb_sc::usb_cdc_bulk_endp::BulkEndpStim;

namespace {

constexpr int kBitSamples = 4;
constexpr int kResetCycles = 3;
constexpr int kBusResetStart = 240;
constexpr int kBusResetLen = 3;
constexpr int kMaxCycles = 420;

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

std::vector<std::uint64_t> build_in_bytes() {
  std::vector<std::uint64_t> bytes;
  for (int i = 0; i < 16; ++i) {
    bytes.push_back(0x40u + static_cast<unsigned>(i));
  }
  return bytes;
}

std::vector<std::uint64_t> build_out_bytes() {
  std::vector<std::uint64_t> bytes;
  for (int i = 0; i < 16; ++i) {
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
  sc_core::sc_out<bool> bus_reset{"bus_reset"};
  sc_core::sc_out<bool> gate{"gate"};
  sc_core::sc_out<bool> app_in_valid{"app_in_valid"};
  sc_core::sc_out<std::uint64_t> app_in_data{"app_in_data"};
  sc_core::sc_out<bool> in_req{"in_req"};
  sc_core::sc_out<bool> in_ready{"in_ready"};
  sc_core::sc_out<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_out<bool> out_valid{"out_valid"};
  sc_core::sc_out<std::uint64_t> out_data{"out_data"};
  sc_core::sc_out<bool> out_err{"out_err"};
  sc_core::sc_out<bool> out_ready{"out_ready"};
  sc_core::sc_out<bool> app_out_ready{"app_out_ready"};
  sc_core::sc_in<std::uint64_t> in_data{"in_data"};
  sc_core::sc_in<bool> in_valid{"in_valid"};
  sc_core::sc_in<bool> app_in_ready{"app_in_ready"};
  sc_core::sc_in<bool> out_nak{"out_nak"};
  sc_core::sc_in<std::uint64_t> app_out_data{"app_out_data"};
  sc_core::sc_in<bool> app_out_valid{"app_out_valid"};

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
  void drive(const BulkEndpStim& s) {
    rst_n.write(s.rst_n);
    bus_reset.write(s.bus_reset);
    gate.write(s.gate);
    app_in_valid.write(s.app_in_valid);
    app_in_data.write(s.app_in_data);
    in_req.write(s.in_req);
    in_ready.write(s.in_ready);
    in_data_ack.write(s.in_data_ack);
    out_valid.write(s.out_valid);
    out_data.write(s.out_data);
    out_err.write(s.out_err);
    out_ready.write(s.out_ready);
    app_out_ready.write(s.app_out_ready);
  }

  BulkEndpOut read_out() {
    BulkEndpOut o;
    o.in.data = in_data.read() & 0xFFu;
    o.in.valid = in_valid.read();
    o.in.ready = app_in_ready.read();
    o.out.nak = out_nak.read();
    o.out.data = app_out_data.read() & 0xFFu;
    o.out.valid = app_out_valid.read();
    return o;
  }

  void run() {
    const std::vector<std::uint64_t> in_bytes = build_in_bytes();
    const std::vector<std::uint64_t> out_bytes = build_out_bytes();
    std::vector<BulkEndpStim> stim;
    std::vector<BulkEndpOut> out;
    BulkEndpContractView oracle;
    std::size_t pi = 0;   // IN app byte index
    std::size_t wi = 0;   // OUT SIE byte index
    int burst_left = 10;
    std::uint32_t rng = 0x13572468u;

    BulkEndpStim s0;
    s0.rst_n = false;
    stim.push_back(s0);
    drive(s0);

    for (int n = 1; n < kMaxCycles; ++n) {
      wait(clk.negedge_event());
      const BulkEndpOut o = read_out();  // pre-edge state at posedge n
      out.push_back(o);

      BulkEndpStim s;
      s.bus_reset = (n >= kBusResetStart && n < kBusResetStart + kBusResetLen);
      s.rst_n = (n >= kResetCycles);
      const bool is_gate = (n % kBitSamples == 0);
      s.gate = s.rst_n && is_gate;
      const int g = n / kBitSamples;

      // ---- application -> IN FIFO ----
      s.app_in_valid = (pi < in_bytes.size());
      s.app_in_data = s.app_in_valid ? in_bytes[pi] : 0;
      if (s.app_in_valid && o.in.ready) {
        ++pi;
      }

      // ---- SIE IN side ----
      if (s.gate && oracle.in_fifo.presented_pending() > 0) {
        if (g < 12) {
          // fill window
        } else if (g <= 20) {
          s.in_ready = true;
        } else if (g == 22) {
          s.in_ready = true;
          s.in_data_ack = true;
        } else if (g == 24) {
          s.in_ready = true;
          s.in_req = true;
        } else {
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

      // ---- SIE OUT side ----
      if (s.gate) {
        if (burst_left > 0 && wi < out_bytes.size() && !o.out.nak) {
          s.out_valid = true;
          s.out_data = out_bytes[wi];
          s.out_ready = true;
          if (!oracle.out_fifo.is_full()) {
            ++wi;
          }
          --burst_left;
        } else if (g > 0 && (g % 13) == 0) {
          s.out_err = true;
          s.out_ready = true;
          burst_left = 10;
        } else {
          s.out_valid = false;
          s.out_ready = true;
          burst_left = 10;
        }
        // ---- application <- OUT FIFO ----
        s.app_out_ready = (g >= 5) && (lcg(rng) % 2u) == 0 && o.out.valid;
      }

      oracle.step(s);
      stim.push_back(s);
      drive(s);
    }
    wait(clk.negedge_event());
    out.push_back(read_out());

    dump(stim, out);
    check_contract_view(stim, out);
    check_architecture(stim, out, in_bytes);

    std::cout << "[sc] usb_cdc_bulk_endp M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<BulkEndpStim>& stim, const std::vector<BulkEndpOut>& out) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " bit_samples=" << kBitSamples << "\n";
    for (const BulkEndpStim& s : stim) {
      char line[160];
      std::snprintf(line, sizeof(line), "%d %d %d %d %02llx %d %d %d %d %02llx %d %d %d\n",
                    s.rst_n ? 1 : 0, s.bus_reset ? 1 : 0, s.gate ? 1 : 0,
                    s.app_in_valid ? 1 : 0, static_cast<unsigned long long>(s.app_in_data),
                    s.in_req ? 1 : 0, s.in_ready ? 1 : 0, s.in_data_ack ? 1 : 0,
                    s.out_valid ? 1 : 0, static_cast<unsigned long long>(s.out_data),
                    s.out_err ? 1 : 0, s.out_ready ? 1 : 0, s.app_out_ready ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << stim.size() << "\n";
    for (const BulkEndpOut& o : out) {
      char line[96];
      std::snprintf(line, sizeof(line), "%02llx %d %d %d %02llx %d\n",
                    static_cast<unsigned long long>(o.in.data), o.in.valid ? 1 : 0,
                    o.in.ready ? 1 : 0, o.out.nak ? 1 : 0,
                    static_cast<unsigned long long>(o.out.data), o.out.valid ? 1 : 0);
      of << line;
    }
  }

  void check_contract_view(const std::vector<BulkEndpStim>& stim,
                           const std::vector<BulkEndpOut>& out) {
    BulkEndpContractView view;
    for (std::size_t k = 0; k < stim.size(); ++k) {
      const BulkEndpOut expected = view.step(stim[k]);
      const BulkEndpOut& got = out[k];
      if (expected.in.valid != got.in.valid) {
        expect(false, "M_A/M_P in_valid mismatch at cycle " + std::to_string(k));
      }
      if (got.in.valid && expected.in.data != got.in.data) {
        expect(false, "M_A/M_P in_data mismatch at cycle " + std::to_string(k));
      }
      expect(expected.in.ready == got.in.ready,
             "M_A/M_P app_in_ready mismatch at cycle " + std::to_string(k));
      if (expected.out.valid != got.out.valid) {
        expect(false, "M_A/M_P app_out_valid mismatch at cycle " + std::to_string(k));
      }
      if (got.out.valid && expected.out.data != got.out.data) {
        expect(false, "M_A/M_P app_out_data mismatch at cycle " + std::to_string(k));
      }
      expect(expected.out.nak == got.out.nak,
             "M_A/M_P out_nak mismatch at cycle " + std::to_string(k));
    }
  }

  // Independent architectural oracle over the two FIFO contracts.
  void check_architecture(const std::vector<BulkEndpStim>& stim,
                          const std::vector<BulkEndpOut>& out,
                          const std::vector<std::uint64_t>& in_bytes) {
    BulkEndpContractView oracle;
    std::vector<std::uint64_t> pushed;
    std::vector<std::uint64_t> read_seq;
    std::vector<std::uint64_t> consumed_seq;
    bool saw_nak = false;
    for (std::size_t k = 0; k < stim.size(); ++k) {
      const BulkEndpStim& s = stim[k];
      const BulkEndpOut pre = (k == 0) ? BulkEndpOut{} : out[k - 1];
      if (k > 0 && s.app_in_valid && pre.in.ready) {
        pushed.push_back(s.app_in_data);  // the IN app handshake is not gated
      }
      if (k > 0 && s.gate && s.in_ready && !s.in_req && !s.in_data_ack && pre.in.valid) {
        expect(pre.in.data == oracle.in_fifo.presented_head(),
               "IN sourced byte is not the FIFO head at cycle " + std::to_string(k));
      }
      if (k > 0 && s.gate && s.app_out_ready && pre.out.valid) {
        consumed_seq.push_back(pre.out.data);
      }
      if (k > 0 && s.gate && !oracle.out_fifo.confirmed_empty() &&
          (!pre.out.valid || (s.app_out_ready && pre.out.valid))) {
        read_seq.push_back(oracle.out_fifo.confirmed_front());
      }
      saw_nak = saw_nak || pre.out.nak;
      oracle.step(s);
    }
    expect(pushed.size() == in_bytes.size() && pushed == in_bytes,
           "IN app handshake did not consume the scripted byte stream");
    expect(read_seq == consumed_seq,
           "the application did not consume the confirmed OUT bytes in FIFO order");
    expect(saw_nak, "out_nak_o never latched while the OUT FIFO was full");
    // bus_reset_i asynchronously clears both sub-FIFOs.
    for (int k = kBusResetStart; k < kBusResetStart + kBusResetLen; ++k) {
      expect(!out[static_cast<std::size_t>(k)].in.valid,
             "in_valid_o high during bus_reset_i at cycle " + std::to_string(k));
      expect(!out[static_cast<std::size_t>(k)].out.valid,
             "app_out_valid_o high during bus_reset_i at cycle " + std::to_string(k));
      expect(!out[static_cast<std::size_t>(k)].out.nak,
             "out_nak_o high during bus_reset_i at cycle " + std::to_string(k));
    }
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
  sc_core::sc_fifo_out<std::uint64_t> oreq{"oreq"};
  sc_core::sc_fifo_in<std::uint64_t> orsp{"orsp"};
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
    const std::vector<std::uint64_t> stream = {0x51u, 0x52u, 0x53u, 0x54u};
    for (const std::uint64_t byte : stream) {
      req.write(byte);
    }
    for (const std::uint64_t byte : stream) {
      if (rsp.read() != byte) {
        ++failures;
        std::cout << "[sc] FAIL: M_A IN wrapper lost FIFO order\n";
      }
    }
    for (const std::uint64_t byte : stream) {
      oreq.write(byte);
    }
    for (const std::uint64_t byte : stream) {
      if (orsp.read() != byte) {
        ++failures;
        std::cout << "[sc] FAIL: M_A OUT wrapper lost FIFO order\n";
      }
    }
    std::cout << "[sc] usb_cdc_bulk_endp M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> bus_reset{"bus_reset"};
  sc_core::sc_signal<bool> gate{"gate"};
  sc_core::sc_signal<bool> app_in_valid{"app_in_valid"};
  sc_core::sc_signal<std::uint64_t> app_in_data{"app_in_data"};
  sc_core::sc_signal<bool> in_req{"in_req"};
  sc_core::sc_signal<bool> in_ready{"in_ready"};
  sc_core::sc_signal<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_signal<bool> out_valid{"out_valid"};
  sc_core::sc_signal<std::uint64_t> out_data{"out_data"};
  sc_core::sc_signal<bool> out_err{"out_err"};
  sc_core::sc_signal<bool> out_ready{"out_ready"};
  sc_core::sc_signal<bool> app_out_ready{"app_out_ready"};
  sc_core::sc_signal<std::uint64_t> in_data{"in_data"};
  sc_core::sc_signal<bool> in_valid{"in_valid"};
  sc_core::sc_signal<bool> app_in_ready{"app_in_ready"};
  sc_core::sc_signal<bool> out_nak{"out_nak"};
  sc_core::sc_signal<std::uint64_t> app_out_data{"app_out_data"};
  sc_core::sc_signal<bool> app_out_valid{"app_out_valid"};

  ScClock clock{"clock"};
  clock.clk(clk);

  BulkEndpCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.bus_reset(bus_reset);
  dut.clk_gate(gate);
  dut.app_in_data(app_in_data);
  dut.app_in_valid(app_in_valid);
  dut.app_in_ready(app_in_ready);
  dut.app_out_data(app_out_data);
  dut.app_out_valid(app_out_valid);
  dut.app_out_ready(app_out_ready);
  dut.in_data(in_data);
  dut.in_valid(in_valid);
  dut.in_req(in_req);
  dut.in_ready(in_ready);
  dut.in_data_ack(in_data_ack);
  dut.out_nak(out_nak);
  dut.out_data(out_data);
  dut.out_valid(out_valid);
  dut.out_err(out_err);
  dut.out_ready(out_ready);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.bus_reset(bus_reset);
  driver.gate(gate);
  driver.app_in_valid(app_in_valid);
  driver.app_in_data(app_in_data);
  driver.in_req(in_req);
  driver.in_ready(in_ready);
  driver.in_data_ack(in_data_ack);
  driver.out_valid(out_valid);
  driver.out_data(out_data);
  driver.out_err(out_err);
  driver.out_ready(out_ready);
  driver.app_out_ready(app_out_ready);
  driver.in_data(in_data);
  driver.in_valid(in_valid);
  driver.app_in_ready(app_in_ready);
  driver.out_nak(out_nak);
  driver.app_out_data(app_out_data);
  driver.app_out_valid(app_out_valid);

  sc_core::sc_fifo<std::uint64_t> arch_req{"arch_req", 4};
  sc_core::sc_fifo<std::uint64_t> arch_rsp{"arch_rsp", 4};
  sc_core::sc_fifo<std::uint64_t> arch_oreq{"arch_oreq", 4};
  sc_core::sc_fifo<std::uint64_t> arch_orsp{"arch_orsp", 4};
  BulkEndpArch arch{"arch"};
  arch.in_bytes(arch_req);
  arch.in_drained(arch_rsp);
  arch.out_bytes(arch_oreq);
  arch.out_drained(arch_orsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);
  arch_check.oreq(arch_oreq);
  arch_check.orsp(arch_orsp);
  arch_check.done = &done_flags;
  arch_check.done_event = &done_event;

  Joiner joiner{"joiner", done_flags, done_event};

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] USB_CDC_BULK_ENDP PAIR PASS\n"
                              : "[sc] USB_CDC_BULK_ENDP PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
