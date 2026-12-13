// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_phy_rx companion pair (RTL module phy_rx).
//
// The stimulus is a USB full-speed line waveform at the bit level (one bit per
// BIT_SAMPLES clk cycles, clk_gate_i high on the first cycle of each bit), so
// it can be built before the simulation starts and dumped verbatim for the RTL
// co-simulation. It covers:
//   * power-on reset and the attach timeline (ST_RESET -> ... -> ST_ENABLED);
//   * sync detection, NRZI decode and stuff-bit removal of a 4-byte packet;
//   * EOP detection;
//   * error paths: SE1 mid-data, bad stuffing, SE0 with no byte pending, and
//     an EOP that is not closed by J;
//   * bus reset (SE0 held past TDETRST) and usb_detach_i.
//
// M_P's observed event stream (byte / EOP / error, in order) is checked against
// M_A, an independent bit-level USB receiver -- not against M_P itself.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_phy_rx_arch.h"
#include "usb_cdc_phy_rx_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_phy_rx::Event;
using cbb_sc::usb_cdc_phy_rx::EventKind;
using cbb_sc::usb_cdc_phy_rx::kByte;
using cbb_sc::usb_cdc_phy_rx::kEop;
using cbb_sc::usb_cdc_phy_rx::kErr;
using cbb_sc::usb_cdc_phy_rx::LineBit;
using cbb_sc::usb_cdc_phy_rx::Params;
using cbb_sc::usb_cdc_phy_rx::PhyRxArch;
using cbb_sc::usb_cdc_phy_rx::PhyRxContractView;
using cbb_sc::usb_cdc_phy_rx::PhyRxCycle;

namespace {

// Gated steps of idle line before the receive phase. The RTL needs
// Params::kAttachGates of them to walk ST_RESET -> ST_DETACHED -> ST_ATTACHED
// -> ST_ENABLED; the margin keeps the receive phase clear of that boundary.
constexpr int kAttachGates = Params::kAttachGates + 22;

struct Stim {
  bool rst_n = true;
  bool gate = false;
  bool rx_en = false;
  bool detach = false;
  bool dp = true;
  bool dn = false;
};

struct Phases {
  int rx_start = 0;
  int se0_start = 0;
  int se0_end = 0;
  int detach_start = 0;
  int detach_end = 0;
  int total = 0;
};

// Bit-level line encoder: mirrors the transmitter rules (sync, NRZI, stuffing,
// EOP) and is used to hand-build the malformed waveforms too.
struct LineEncoder {
  bool level = true;  // idle J
  int ones = 0;
  std::vector<LineBit> out;

  LineBit hold() const { return LineBit{level, !level}; }
  LineBit toggle() {
    level = !level;
    return LineBit{level, !level};
  }
  void push(const LineBit& b) { out.push_back(b); }
  void sync() {
    for (int i = 0; i < 7; ++i) push(toggle());
    push(hold());
    ones = 1;  // the sync's trailing one opens the run (RTL convention)
  }
  void data(const std::vector<std::uint64_t>& bytes) {
    for (std::uint64_t byte : bytes) {
      for (int i = 0; i < 8; ++i) {
        const bool bit = ((byte >> i) & 1u) != 0;
        if (ones == 6) {
          push(toggle());
          ones = 0;
        }
        push(bit ? hold() : toggle());
        ones = bit ? ones + 1 : 0;
      }
    }
  }
};

class Builder {
 public:
  std::vector<Stim> stim;
  std::vector<LineBit> rx_bits;
  Phases ph;

  void reset_phase() {
    for (int i = 0; i < Params::kBitSamples; ++i) {
      Stim s;
      s.rst_n = false;
      stim.push_back(s);
    }
  }

  void cycles(int n, bool dp, bool dn, bool rx_en, bool detach) {
    for (int i = 0; i < n; ++i) {
      Stim s;
      s.rst_n = true;
      s.gate = (static_cast<int>(stim.size()) % Params::kBitSamples) == 0;
      s.rx_en = rx_en;
      s.detach = detach;
      s.dp = dp;
      s.dn = dn;
      stim.push_back(s);
    }
  }

  void bit(const LineBit& b, bool rx_en = true, bool detach = false) {
    rx_bits.push_back(b);
    cycles(Params::kBitSamples, b.dp, b.dn, rx_en, detach);
  }
  void bits(const std::vector<LineBit>& v) {
    for (const LineBit& b : v) bit(b);
  }
  void idle_bits(int n) {
    for (int i = 0; i < n; ++i) bit(LineBit{true, false});
  }
};

void build_stimulus(Builder& b) {
  b.reset_phase();
  // Power-on: the attach timeline runs while the bus idles in J.
  b.cycles(kAttachGates * Params::kBitSamples, true, false, true, false);
  b.ph.rx_start = static_cast<int>(b.stim.size());

  b.idle_bits(4);
  // Packet 1: sync + 0xFF/0x3F/0x7E/0x01. Its first data bit is a one, so the
  // run opened by the sync's trailing one is stuffed after five data ones.
  b.bits(PhyRxContractView::encode_packet({0xFFu, 0x3Fu, 0x7Eu, 0x01u}));
  b.idle_bits(4);
  // Packet 2: first data bit is a zero, so the run restarts and every byte is
  // stuffed the plain USB way.
  b.bits(PhyRxContractView::encode_packet({0x7Eu, 0x55u, 0x00u}));
  b.idle_bits(4);

  // Error 1: SE1 in the middle of a byte.
  {
    LineEncoder e;
    e.sync();
    e.push(e.toggle());  // data bit 0
    e.push(e.hold());    // data bit 1
    b.bits(e.out);
    b.bit(LineBit{true, true});  // SE1 -> ST_RX_ERR
  }
  b.idle_bits(4);

  // Error 2: six ones then a hold where the stuff bit belongs.
  {
    LineEncoder e;
    e.sync();
    e.push(e.toggle());  // data bit 0 resets the run counter
    for (int i = 0; i < 6; ++i) e.push(e.hold());  // six ones
    e.push(e.hold());  // a seventh one: bad stuffing -> ST_RX_ERR
    b.bits(e.out);
  }
  b.idle_bits(4);

  // Error 3: SE0 with no byte pending (incomplete shift register).
  {
    LineEncoder e;
    e.sync();
    e.push(e.toggle());
    e.push(e.hold());
    e.push(e.toggle());
    b.bits(e.out);
    b.bit(LineBit{false, false});
    b.bit(LineBit{false, false});
    b.bit(LineBit{true, false});
  }
  b.idle_bits(4);

  // Error 4: a good byte, EOP, but the EOP is not closed by J.
  {
    LineEncoder e;
    e.sync();
    e.data({0x55u});
    b.bits(e.out);
    b.bit(LineBit{false, false});
    b.bit(LineBit{false, false});
    b.bit(LineBit{false, true});  // K instead of J -> ST_RX_ERR
  }
  b.idle_bits(4);

  // Error 5: a single SE0 mid-data -- not the pair an EOP needs. The pending
  // byte is emitted at the SE0, then the J trips ST_RX_ERR.
  {
    LineEncoder e;
    e.sync();
    e.data({0x55u});
    b.bits(e.out);
    b.bit(LineBit{false, false});
    b.bit(LineBit{true, false});
  }
  b.idle_bits(4);

  // Dribble path: the byte completes on a trailing one, so the register is
  // already 0x180 and a single SE0 is enough for EOP.
  {
    LineEncoder e;
    e.sync();
    e.data({0x55u});
    e.push(e.hold());
    b.bits(e.out);
    b.bit(LineBit{false, false});
    b.bit(LineBit{true, false});
  }
  b.idle_bits(4);

  // Bus reset: hold SE0 past TDETRST (cnt_q[5], 32 gated steps).
  b.ph.se0_start = static_cast<int>(b.stim.size());
  for (int i = 0; i < 44; ++i) b.bit(LineBit{false, false});
  b.ph.se0_end = static_cast<int>(b.stim.size());
  b.idle_bits(4);

  // usb_detach_i: bus_reset_o high and dp_pu_o low while detaching.
  b.ph.detach_start = static_cast<int>(b.stim.size());
  for (int i = 0; i < 8; ++i) b.bit(LineBit{true, false}, true, true);
  b.ph.detach_end = static_cast<int>(b.stim.size());
  b.idle_bits(8);

  b.ph.total = static_cast<int>(b.stim.size());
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
  sc_core::sc_out<bool> rx_en{"rx_en"};
  sc_core::sc_out<bool> detach{"detach"};
  sc_core::sc_out<bool> dp{"dp"};
  sc_core::sc_out<bool> dn{"dn"};
  sc_core::sc_in<std::uint64_t> rx_data{"rx_data"};
  sc_core::sc_in<bool> rx_valid{"rx_valid"};
  sc_core::sc_in<bool> rx_err{"rx_err"};
  sc_core::sc_in<bool> bus_reset{"bus_reset"};
  sc_core::sc_in<bool> rx_ready{"rx_ready"};
  sc_core::sc_in<bool> dp_pu{"dp_pu"};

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
    rx_en.write(s.rx_en);
    detach.write(s.detach);
    dp.write(s.dp);
    dn.write(s.dn);
  }

  void record() {
    data_log.push_back(rx_data.read() & 0xFFu);
    valid_log.push_back(rx_valid.read());
    err_log.push_back(rx_err.read());
    ready_log.push_back(rx_ready.read());
    reset_log.push_back(bus_reset.read());
    pu_log.push_back(dp_pu.read());
  }

  void run() {
    Builder b;
    build_stimulus(b);
    const std::vector<Stim>& stim = b.stim;
    const int total = static_cast<int>(stim.size());

    drive(stim[0]);
    for (int n = 1; n < total; ++n) {
      wait(clk.negedge_event());
      record();
      drive(stim[n]);
    }
    wait(clk.negedge_event());
    record();

    dump(stim);
    check_events(b);
    check_contract(b);

    std::cout << "[sc] usb_cdc_phy_rx M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " bit_samples=" << Params::kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d %d %d %d\n", s.rst_n ? 1 : 0,
                    s.gate ? 1 : 0, s.rx_en ? 1 : 0, s.detach ? 1 : 0, s.dp ? 1 : 0,
                    s.dn ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << stim.size() << "\n";
    for (std::size_t i = 0; i < stim.size(); ++i) {
      char line[64];
      std::snprintf(line, sizeof(line), "%02llx %d %d %d %d %d\n",
                    static_cast<unsigned long long>(data_log[i]), valid_log[i] ? 1 : 0,
                    err_log[i] ? 1 : 0, reset_log[i] ? 1 : 0, ready_log[i] ? 1 : 0,
                    pu_log[i] ? 1 : 0);
      of << line;
    }
  }

  // M_P's event stream, taken from the output pulses, must equal M_A's decode
  // of the very same line waveform.
  void check_events(const Builder& b) {
    std::vector<Event> observed;
    bool pv = false, pe = false, pr = false;
    for (std::size_t i = 0; i < valid_log.size(); ++i) {
      if (valid_log[i] && !pv) {
        observed.push_back(Event{kByte, static_cast<std::uint8_t>(data_log[i])});
      }
      if (err_log[i] && !pe) observed.push_back(Event{kErr, 0});
      if (ready_log[i] && !pr && !valid_log[i] && !err_log[i]) observed.push_back(Event{kEop, 0});
      pv = valid_log[i];
      pe = err_log[i];
      pr = ready_log[i];
    }
    const std::vector<Event> expected = PhyRxContractView::decode(b.rx_bits);
    expect(observed.size() == expected.size(),
           "event count: M_P " + std::to_string(observed.size()) + " vs M_A " +
               std::to_string(expected.size()));
    std::cout << "[sc] M_A events: " << expected << "\n";
    std::cout << "[sc] M_P events: " << observed << "\n";
    const std::size_t n = std::min(observed.size(), expected.size());
    for (std::size_t i = 0; i < n; ++i) {
      if (observed[i] != expected[i]) {
        expect(false, "event " + std::to_string(i) + " M_P " + std::to_string(observed[i].kind) +
                          "/0x" + std::to_string(observed[i].data) + " vs M_A " +
                          std::to_string(expected[i].kind) + "/0x" +
                          std::to_string(expected[i].data));
        break;
      }
    }
  }

  void check_contract(const Builder& b) {
    const Phases& ph = b.ph;
    expect(ph.rx_start > 0 && ph.total > ph.rx_start, "stimulus phases not built");
    // dp_pu_o: low at power-on, high once enabled, low again after detach.
    expect(!pu_log[1], "dp_pu_o high during power-on reset");
    expect(pu_log[ph.rx_start], "dp_pu_o low in the enabled state");
    expect(!pu_log[ph.total - 1], "dp_pu_o high after usb_detach_i");
    // bus_reset_o: low on an idle J bus, high while SE0 is held, low after.
    expect(!reset_log[ph.rx_start], "bus_reset_o high on an idle bus");
    expect(reset_log[ph.se0_end - 1], "bus_reset_o low after SE0 held past TDETRST");
    expect(!reset_log[ph.se0_end + 4 * Params::kBitSamples],
           "bus_reset_o stuck high after SE0 released");
    // usb_detach_i: bus_reset_o high for as long as the detach lasts.
    expect(reset_log[ph.detach_end - 1], "bus_reset_o low during usb_detach_i");
    // rx_valid_o / rx_err_o / rx_ready_o are one clk_gate_i period wide.
    check_pulse_width(valid_log, "rx_valid_o");
    check_pulse_width(err_log, "rx_err_o");
    check_pulse_width(ready_log, "rx_ready_o");
    int ready_cycles = 0;
    for (std::size_t i = 0; i < ready_log.size(); ++i) {
      if (ready_log[i]) ++ready_cycles;
    }
    expect(ready_cycles > 0, "rx_ready_o never asserted");
  }

  void check_pulse_width(const std::vector<bool>& log, const std::string& what) {
    int run = 0;
    int longest = 0;
    for (bool v : log) {
      run = v ? run + 1 : 0;
      longest = std::max(longest, run);
    }
    expect(longest > 0, what + " never asserted");
    expect(longest <= Params::kBitSamples,
           what + " asserted for " + std::to_string(longest) + " cycles, contract says one "
               "clk_gate_i period (" + std::to_string(Params::kBitSamples) + ")");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint64_t> data_log;
  std::vector<bool> valid_log;
  std::vector<bool> err_log;
  std::vector<bool> ready_log;
  std::vector<bool> reset_log;
  std::vector<bool> pu_log;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<std::vector<LineBit>> line{"line"};
  sc_core::sc_fifo_in<std::vector<Event>> events{"events"};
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
    if (!PhyRxContractView::self_check()) {
      ++failures;
      std::cout << "[sc] FAIL: M_A oracle self-check (encode/decode round trip)\n";
    }
    Builder b;
    build_stimulus(b);
    line.write(b.rx_bits);
    const std::vector<Event> got = events.read();
    const std::vector<Event> expected = PhyRxContractView::decode(b.rx_bits);
    if (got != expected) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper mismatch\n";
    }
    std::cout << "[sc] usb_cdc_phy_rx M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> rx_en{"rx_en"};
  sc_core::sc_signal<bool> detach{"detach"};
  sc_core::sc_signal<bool> dp{"dp"};
  sc_core::sc_signal<bool> dn{"dn"};
  sc_core::sc_signal<std::uint64_t> rx_data{"rx_data"};
  sc_core::sc_signal<bool> rx_valid{"rx_valid"};
  sc_core::sc_signal<bool> rx_err{"rx_err"};
  sc_core::sc_signal<bool> bus_reset{"bus_reset"};
  sc_core::sc_signal<bool> rx_ready{"rx_ready"};
  sc_core::sc_signal<bool> dp_pu{"dp_pu"};

  ScClock clock{"clock"};
  clock.clk(clk);

  PhyRxCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn(rst_n);
  dut.clk_gate(gate);
  dut.rx_en(rx_en);
  dut.usb_detach(detach);
  dut.dp_rx(dp);
  dut.dn_rx(dn);
  dut.rx_data(rx_data);
  dut.rx_valid(rx_valid);
  dut.rx_err(rx_err);
  dut.bus_reset(bus_reset);
  dut.rx_ready(rx_ready);
  dut.dp_pu(dp_pu);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.gate(gate);
  driver.rx_en(rx_en);
  driver.detach(detach);
  driver.dp(dp);
  driver.dn(dn);
  driver.rx_data(rx_data);
  driver.rx_valid(rx_valid);
  driver.rx_err(rx_err);
  driver.bus_reset(bus_reset);
  driver.rx_ready(rx_ready);
  driver.dp_pu(dp_pu);

  sc_core::sc_fifo<std::vector<LineBit>> arch_line{"arch_line", 4};
  sc_core::sc_fifo<std::vector<Event>> arch_events{"arch_events", 4};
  PhyRxArch arch{"arch"};
  arch.line(arch_line);
  arch.events(arch_events);
  ArchCheck arch_check{"arch_check"};
  arch_check.line(arch_line);
  arch_check.events(arch_events);
  arch_check.done = &done_flags;
  arch_check.done_event = &done_event;

  Joiner joiner{"joiner", done_flags, done_event};

  sc_core::sc_start();
  const int failures = driver.failures + arch_check.failures;
  std::cout << (failures == 0 ? "[sc] USB_CDC_PHY_RX PAIR PASS\n"
                              : "[sc] USB_CDC_PHY_RX PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
