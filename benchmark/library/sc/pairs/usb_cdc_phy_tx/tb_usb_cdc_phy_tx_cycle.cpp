// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_phy_tx companion pair (RTL module phy_tx).
//
// The driver builds the stimulus on the fly so the tx_valid/tx_ready handshake
// is respected: a byte is presented until the cycle whose gated edge reports
// tx_ready_o high, which is the edge that latches it. The stimulus is dumped
// afterwards for the RTL co-simulation, so both sides see the same waveform.
//
//   1. dumps build/stim.txt + build/sc_out.txt;
//   2. checks the emitted line bits (dp,dn) against the M_A packet-level view;
//   3. re-checks the idle contract: with tx_en_o low the line must sit in J.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_phy_tx_arch.h"
#include "usb_cdc_phy_tx_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_phy_tx::LineBit;
using cbb_sc::usb_cdc_phy_tx::Params;
using cbb_sc::usb_cdc_phy_tx::PhyTxArch;
using cbb_sc::usb_cdc_phy_tx::PhyTxContractView;
using cbb_sc::usb_cdc_phy_tx::PhyTxCycle;
using cbb_sc::usb_cdc_phy_tx::TxRequest;

namespace {

constexpr int kResetCycles = 3;
constexpr int kTail = 8;
constexpr int kMaxCycles = 3000;

struct Stim {
  bool rst_n = true;
  bool gate = false;
  bool valid = false;
  std::uint64_t data = 0;
};

std::vector<std::vector<std::uint64_t>> build_packets() {
  return {
      {0x80u, 0xFFu, 0x00u, 0xAAu, 0x55u, 0xE1u, 0x3Cu, 0xFFu, 0xFFu, 0x01u},
      {0x12u},
      {0x7Fu, 0x80u},
  };
}

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> gate{"gate"};
  sc_core::sc_out<bool> valid{"valid"};
  sc_core::sc_out<std::uint64_t> data{"data"};
  sc_core::sc_in<bool> tx_en{"tx_en"};
  sc_core::sc_in<bool> dp_tx{"dp_tx"};
  sc_core::sc_in<bool> dn_tx{"dn_tx"};
  sc_core::sc_in<bool> tx_ready{"tx_ready"};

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
    valid.write(s.valid);
    data.write(s.data);
  }

  void record_prev() {
    en_log.push_back(tx_en.read());
    dp_log.push_back(dp_tx.read());
    dn_log.push_back(dn_tx.read());
    ready_log.push_back(tx_ready.read());
  }

  void run() {
    const std::vector<std::vector<std::uint64_t>> packets = build_packets();
    std::vector<Stim> stim;
    std::vector<LineBit> emitted;
    std::vector<int> emitted_cycle;

    std::size_t packet_idx = 0;
    std::size_t byte_idx = 0;
    int idle_run = 0;
    bool collecting = false;
    bool was_active = false;
    bool pending_advance = false;

    Stim first;
    first.rst_n = false;
    first.gate = false;
    stim.push_back(first);
    drive(first);

    for (int n = 1; n < kMaxCycles; ++n) {
      wait(clk.negedge_event());
      const bool prev_en = tx_en.read();
      const bool prev_ready = tx_ready.read();
      record_prev();
      const bool prev_gate = stim[static_cast<std::size_t>(n - 1)].gate;
      const bool prev_active = was_active;

      // A gated edge advances the PHY by one bit. Collect the line state for
      // every gated cycle from the first active one through the first inactive
      // one (the last EOP bit lands on the cycle the FSM returns to IDLE).
      if (prev_gate) {
        if (!prev_active && prev_en) {
          collecting = true;
        }
        if (collecting) {
          emitted.push_back(LineBit{dp_tx.read(), dn_tx.read()});
          emitted_cycle.push_back(n - 1);
          if (prev_active && !prev_en) {
            collecting = false;
          }
        }
      }
      was_active = prev_en;

      // Handshake. tx_ready_o is asserted on the gated edge that sets up the
      // next byte (the RTL's comb block re-evaluates after the register
      // update), and the byte itself is latched by the FOLLOWING gated edge, so
      // the advance happens one gated step after ready is seen.
      if (prev_gate) {
        if (pending_advance) {
          pending_advance = false;
          if (packet_idx < packets.size() && byte_idx < packets[packet_idx].size()) {
            ++byte_idx;
          }
        } else if (prev_ready) {
          pending_advance = true;
        }
      }

      if (prev_en) {
        idle_run = 0;
      } else if (byte_idx >= packets[packet_idx].size()) {
        ++idle_run;
        if (idle_run >= 3 && packet_idx + 1 < packets.size()) {
          ++packet_idx;
          byte_idx = 0;
          idle_run = 0;
        }
      }

      Stim cur;
      cur.rst_n = (n >= kResetCycles);
      cur.gate = cur.rst_n && (n % Params::kBitSamples == 0);
      if (cur.rst_n && byte_idx < packets[packet_idx].size()) {
        cur.valid = true;
        cur.data = packets[packet_idx][byte_idx];
      }
      stim.push_back(cur);
      drive(cur);

      if (packet_idx + 1 >= packets.size() &&
          byte_idx >= packets[packet_idx].size() && !prev_en && idle_run >= 2) {
        for (int t = 0; t < kTail; ++t) {
          wait(clk.negedge_event());
          record_prev();
          Stim tail;
          tail.rst_n = true;
          tail.gate = ((n + 1 + t) % Params::kBitSamples == 0);
          stim.push_back(tail);
          drive(tail);
        }
        break;
      }
    }

    // One final sample so the last stimulus cycle has an expectation too.
    wait(clk.negedge_event());
    record_prev();

    dump(stim);
    check_packets(packets, emitted, emitted_cycle);
    check_idle(stim);

    std::cout << "[sc] usb_cdc_phy_tx M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " bit_samples=" << Params::kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %02llx\n", s.rst_n ? 1 : 0,
                    s.gate ? 1 : 0, s.valid ? 1 : 0,
                    static_cast<unsigned long long>(s.data));
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << stim.size() << "\n";
    for (std::size_t i = 0; i < stim.size(); ++i) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d\n", en_log[i] ? 1 : 0,
                    dp_log[i] ? 1 : 0, dn_log[i] ? 1 : 0, ready_log[i] ? 1 : 0);
      of << line;
    }
  }

  // The emitted (dp,dn) sequence must equal the M_A packet encoding.
  void check_packets(const std::vector<std::vector<std::uint64_t>>& packets,
                     const std::vector<LineBit>& emitted,
                     const std::vector<int>& emitted_cycle) {
    std::vector<LineBit> expected;
    for (const auto& p : packets) {
      const std::vector<LineBit> e = PhyTxContractView::encode(p);
      expected.insert(expected.end(), e.begin(), e.end());
    }
    expect(emitted.size() == expected.size(),
           "emitted " + std::to_string(emitted.size()) + " line bits, M_A expects " +
               std::to_string(expected.size()));
    const std::size_t n = std::min(emitted.size(), expected.size());
    for (std::size_t i = 0; i < n; ++i) {
      if (emitted[i].dp != expected[i].dp || emitted[i].dn != expected[i].dn) {
        expect(false, "M_A/M_P line mismatch at emitted bit " + std::to_string(i) +
                          " (cycle " + std::to_string(emitted_cycle[i]) + "): m_p=(" +
                          std::to_string(emitted[i].dp ? 1 : 0) + "," +
                          std::to_string(emitted[i].dn ? 1 : 0) + ") m_a=(" +
                          std::to_string(expected[i].dp ? 1 : 0) + "," +
                          std::to_string(expected[i].dn ? 1 : 0) + ")");
        break;
      }
    }
  }

  // With tx_en_o low the line must sit in the idle J state.
  void check_idle(const std::vector<Stim>& stim) {
    int idle_cycles = 0;
    for (std::size_t i = 0; i < en_log.size() && i < stim.size(); ++i) {
      if (!stim[i].rst_n) {
        continue;
      }
      if (!en_log[i]) {
        ++idle_cycles;
        expect(dp_log[i] && !dn_log[i],
               "line not idle (J) while tx_en is low at cycle " + std::to_string(i));
      }
    }
    expect(idle_cycles > 0, "stimulus never idled the PHY");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<bool> en_log;
  std::vector<bool> dp_log;
  std::vector<bool> dn_log;
  std::vector<bool> ready_log;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<TxRequest> req{"req"};
  sc_core::sc_fifo_in<std::vector<LineBit>> rsp{"rsp"};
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
    for (const auto& p : build_packets()) {
      TxRequest request;
      request.bytes = p;
      req.write(request);
      const std::vector<LineBit> got = rsp.read();
      const std::vector<LineBit> expected = PhyTxContractView::encode(p);
      if (got.size() != expected.size()) {
        ++failures;
        std::cout << "[sc] FAIL: M_A wrapper length\n";
        continue;
      }
      for (std::size_t i = 0; i < got.size(); ++i) {
        if (got[i].dp != expected[i].dp || got[i].dn != expected[i].dn) {
          ++failures;
          std::cout << "[sc] FAIL: M_A wrapper bit " << i << "\n";
          break;
        }
      }
    }
    std::cout << "[sc] usb_cdc_phy_tx M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> valid{"valid"};
  sc_core::sc_signal<std::uint64_t> data{"data"};
  sc_core::sc_signal<bool> tx_en{"tx_en"};
  sc_core::sc_signal<bool> dp_tx{"dp_tx"};
  sc_core::sc_signal<bool> dn_tx{"dn_tx"};
  sc_core::sc_signal<bool> tx_ready{"tx_ready"};

  ScClock clock{"clock"};
  clock.clk(clk);

  PhyTxCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.clk_gate(gate);
  dut.tx_valid(valid);
  dut.tx_data(data);
  dut.tx_en(tx_en);
  dut.dp_tx(dp_tx);
  dut.dn_tx(dn_tx);
  dut.tx_ready(tx_ready);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.gate(gate);
  driver.valid(valid);
  driver.data(data);
  driver.tx_en(tx_en);
  driver.dp_tx(dp_tx);
  driver.dn_tx(dn_tx);
  driver.tx_ready(tx_ready);

  sc_core::sc_fifo<TxRequest> arch_req{"arch_req", 4};
  sc_core::sc_fifo<std::vector<LineBit>> arch_rsp{"arch_rsp", 4};
  PhyTxArch arch{"arch"};
  arch.req(arch_req);
  arch.rsp(arch_rsp);
  ArchCheck arch_check{"arch_check"};
  arch_check.req(arch_req);
  arch_check.rsp(arch_rsp);
  arch_check.done = &done_flags;
  arch_check.done_event = &done_event;

  Joiner joiner{"joiner", done_flags, done_event};

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] USB_CDC_PHY_TX PAIR PASS\n"
                              : "[sc] USB_CDC_PHY_TX PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
