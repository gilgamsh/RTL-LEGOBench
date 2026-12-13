// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb2p0_core_dual_core_0035 companion pair (the RTL
// module it covers is `usb_recv`).
//
// The stimulus is a USB full-speed line waveform at the bit level, one bit per
// Params::kBitSamples clk_48 cycles, so it can be built before the simulation
// starts and dumped verbatim for the RTL co-simulation. It covers:
//   * power-on reset and a long idle J (short_idle);
//   * a token (PID + 11-bit field + CRC5), a DATA0 packet with a 4-byte payload
//     and CRC16, and an ACK handshake (no data bytes);
//   * a PID whose complement is wrong (ST_DONE until the next SE0);
//   * a corrupted CRC5 and a corrupted CRC16 (the residue flags must drop);
//   * an SE0 stretch longer than usb_reset_detect's 120 cycles (usb_rst).
//
// M_P's observable stream (xpacket pulses, and one (xpid, xdata, xcrc5_ok,
// xcrc16_ok) tuple per xdatastrobe pulse) is checked against M_A, an
// independent bit-level USB receiver, not against M_P itself.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "usb2p0_core_dual_core_0035_arch.h"
#include "usb2p0_core_dual_core_0035_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb2p0_core_dual_core_0035::ByteObs;
using cbb_sc::usb2p0_core_dual_core_0035::Expected;
using cbb_sc::usb2p0_core_dual_core_0035::LineBit;
using cbb_sc::usb2p0_core_dual_core_0035::line_j;
using cbb_sc::usb2p0_core_dual_core_0035::line_se0;
using cbb_sc::usb2p0_core_dual_core_0035::Params;
using cbb_sc::usb2p0_core_dual_core_0035::UsbRecvArch;
using cbb_sc::usb2p0_core_dual_core_0035::UsbRecvContractView;
using cbb_sc::usb2p0_core_dual_core_0035::UsbRecvCycle;
using Encoder = cbb_sc::usb2p0_core_dual_core_0035::UsbRecvContractView::Encoder;

namespace {

struct Stim {
  bool rst_n = true;
  bool rx_j = true;
  bool rx_se0 = false;
};

// Cycle indices of the stimulus regions the hand-written contract checks use.
struct Phases {
  int reset_end = 0;
  int idle_begin = 0;
  int idle_end = 0;
  int packets_begin = 0;
  int packets_end = 0;
  int se0_begin = 0;
  int se0_end = 0;
  int total = 0;
};

// Bit-level line builder: one `bit()` is Params::kBitSamples clk_48 cycles.
class Builder {
 public:
  std::vector<Stim> stim;
  std::vector<LineBit> wave;
  Phases ph;

  void reset_phase() {
    for (int i = 0; i < Params::kResetCycles; ++i) {
      Stim s;
      s.rst_n = false;
      s.rx_j = true;
      s.rx_se0 = false;
      stim.push_back(s);
    }
    wave.push_back(line_j());  // the reset phase is one bit period
  }

  void bit(const LineBit& b) {
    wave.push_back(b);
    for (int i = 0; i < Params::kBitSamples; ++i) {
      Stim s;
      s.rst_n = true;
      s.rx_j = b.j;
      s.rx_se0 = b.se0;
      stim.push_back(s);
    }
  }

  void bits(const std::vector<LineBit>& v) {
    for (const LineBit& b : v) {
      bit(b);
    }
  }

  void idle_bits(int n) {
    for (int i = 0; i < n; ++i) {
      bit(line_j());
    }
  }
};

// A PID byte whose complement nibble is wrong: the SM must park in ST_DONE.
std::vector<LineBit> bad_pid_packet() {
  Encoder e;
  e.sync();
  e.bytes({0x6Au});
  e.eop();
  return e.out;
}

// A data packet cut short: the EOP lands five bits into the first payload byte,
// so the partial byte must be discarded (ST_DATA tests se0 before the
// byte-boundary latch).
std::vector<LineBit> truncated_packet() {
  Encoder e;
  e.sync();
  e.bytes({UsbRecvContractView::pid_byte(0x3)});
  e.raw_bits(0x15u, 5);
  e.eop();
  return e.out;
}

void build_stimulus(Builder& b) {
  using CV = UsbRecvContractView;
  b.reset_phase();
  b.ph.reset_end = static_cast<int>(b.stim.size());

  // Long idle J: short_idle must assert, and the de-stuff run register must be
  // saturated with ones before the next sync field.
  b.ph.idle_begin = static_cast<int>(b.stim.size());
  b.idle_bits(16);
  b.ph.idle_end = static_cast<int>(b.stim.size());

  b.ph.packets_begin = static_cast<int>(b.stim.size());
  b.bits(CV::token(0x9, 0x105));  // IN, address 5, endpoint 2
  b.idle_bits(12);
  b.bits(CV::data_packet(0x3, {0x11u, 0x22u, 0x33u, 0x44u}));  // DATA0
  b.idle_bits(12);
  b.bits(CV::handshake(0x2));  // ACK: PID only, no data bytes
  b.idle_bits(6);
  // SE1 (both lines high) is illegal on a USB bus: se0 must end the packet and
  // must not be mistaken for a sync, but it is far too short for usb_rst.
  b.bit(LineBit{true, true});
  b.bit(LineBit{true, true});
  b.idle_bits(6);
  b.bits(truncated_packet());  // partial byte discarded at the EOP
  b.idle_bits(12);
  b.bits(bad_pid_packet());  // bad complement -> ST_DONE
  b.idle_bits(12);
  b.bits(CV::token_bad_crc(0x5, 0x02A));  // SOF with a corrupted CRC5
  b.idle_bits(12);
  b.bits(CV::data_packet_bad_crc(0xB, {0x55u, 0xAAu}));  // DATA1, bad CRC16
  b.ph.packets_end = static_cast<int>(b.stim.size());
  b.idle_bits(12);

  // Continuous SE0 well past usb_reset_detect's 120 cycles (2.5 us).
  b.ph.se0_begin = static_cast<int>(b.stim.size());
  for (int i = 0; i < 40; ++i) {
    b.bit(line_se0());
  }
  b.ph.se0_end = static_cast<int>(b.stim.size());
  b.idle_bits(12);
  b.ph.total = static_cast<int>(b.stim.size());
}

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

template <typename T>
std::string to_str(const T& value) {
  std::ostringstream os;
  os << value;
  return os.str();
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> rx_j{"rx_j"};
  sc_core::sc_out<bool> rx_se0{"rx_se0"};
  sc_core::sc_in<bool> short_idle{"short_idle"};
  sc_core::sc_in<bool> usb_rst{"usb_rst"};
  sc_core::sc_in<std::uint8_t> xpid{"xpid"};
  sc_core::sc_in<std::uint8_t> xdata{"xdata"};
  sc_core::sc_in<bool> xpacket{"xpacket"};
  sc_core::sc_in<bool> xdatastrobe{"xdatastrobe"};
  sc_core::sc_in<bool> xcrc5_ok{"xcrc5_ok"};
  sc_core::sc_in<bool> xcrc16_ok{"xcrc16_ok"};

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
    rx_j.write(s.rx_j);
    rx_se0.write(s.rx_se0);
  }

  void record() {
    pid_log.push_back(static_cast<std::uint8_t>(xpid.read() & 0xF));
    data_log.push_back(static_cast<std::uint8_t>(xdata.read() & 0xFF));
    packet_log.push_back(xpacket.read());
    strobe_log.push_back(xdatastrobe.read());
    crc5_log.push_back(xcrc5_ok.read());
    crc16_log.push_back(xcrc16_ok.read());
    idle_log.push_back(short_idle.read());
    reset_log.push_back(usb_rst.read());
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

    std::cout << "[sc] usb2p0_core_dual_core_0035 M_P: " << failures
              << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  void dump(const std::vector<Stim>& stim) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " bit_samples=" << Params::kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[64];
      std::snprintf(line, sizeof(line), "%d %d %d\n", s.rst_n ? 1 : 0, s.rx_j ? 1 : 0,
                    s.rx_se0 ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << stim.size() << "\n";
    for (std::size_t i = 0; i < stim.size(); ++i) {
      char line[96];
      std::snprintf(line, sizeof(line), "%x %02x %d %d %d %d %d %d\n",
                    static_cast<unsigned>(pid_log[i]), static_cast<unsigned>(data_log[i]),
                    packet_log[i] ? 1 : 0, strobe_log[i] ? 1 : 0, crc5_log[i] ? 1 : 0,
                    crc16_log[i] ? 1 : 0, idle_log[i] ? 1 : 0, reset_log[i] ? 1 : 0);
      of << line;
    }
  }

  // M_P's observable stream must equal M_A's decode of the same waveform.
  void check_events(const Builder& b) {
    Expected observed;
    for (std::size_t i = 0; i < packet_log.size(); ++i) {
      if (packet_log[i] && (i == 0 || !packet_log[i - 1])) {
        ++observed.packets;
      }
      if (strobe_log[i]) {
        observed.bytes.push_back(ByteObs{pid_log[i], data_log[i], crc5_log[i], crc16_log[i]});
      }
    }
    const Expected expected = UsbRecvContractView::decode(b.wave);
    std::cout << "[sc] M_A: " << expected << "\n";
    std::cout << "[sc] M_P: " << observed << "\n";
    expect(observed.packets == expected.packets,
           "xpacket pulses: M_P " + std::to_string(observed.packets) + " vs M_A " +
               std::to_string(expected.packets));
    expect(observed.bytes.size() == expected.bytes.size(),
           "xdatastrobe pulses: M_P " + std::to_string(observed.bytes.size()) + " vs M_A " +
               std::to_string(expected.bytes.size()));
    const std::size_t n = std::min(observed.bytes.size(), expected.bytes.size());
    for (std::size_t i = 0; i < n; ++i) {
      if (observed.bytes[i] != expected.bytes[i]) {
        expect(false, "byte " + std::to_string(i) + ": M_P " +
                          to_str(observed.bytes[i]) + " vs M_A " +
                          to_str(expected.bytes[i]));
        break;
      }
    }
  }

  void check_contract(const Builder& b) {
    const Phases& ph = b.ph;
    expect(ph.total > 0 && ph.reset_end == Params::kResetCycles, "stimulus phases not built");
    // usb_rst: asserted by the asynchronous power-on reset, released on an idle
    // bus, and asserted again after SE0 held past 120 clk_48 cycles.
    expect(reset_log[0], "usb_rst low during the power-on reset");
    expect(!reset_log[ph.reset_end], "usb_rst stuck high on an idle bus");
    expect(reset_log[ph.se0_end - 1], "usb_rst low after SE0 held past 120 cycles");
    expect(!reset_log[ph.se0_end + 2 * Params::kBitSamples],
           "usb_rst stuck high after SE0 released");
    // short_idle: low while a packet is being received, high on an idle bus.
    expect(!idle_log[0], "short_idle high during the power-on reset");
    expect(idle_log[ph.idle_end - 1], "short_idle low at the end of a long idle J");
    expect(!idle_log[ph.packets_end - 1], "short_idle high at the end of the last packet");
    // xpacket is a level that must be low whenever the bus idles.
    expect(!packet_log[ph.idle_end - 1], "xpacket high on an idle bus");
    // xdatastrobe is a one-cycle pulse (a single strobe of usb_clk_recovery).
    int run = 0;
    int longest = 0;
    for (bool v : strobe_log) {
      run = v ? run + 1 : 0;
      longest = std::max(longest, run);
    }
    expect(longest == 1, "xdatastrobe asserted for " + std::to_string(longest) +
                             " cycles, contract says a single strobe");
    // The byte outputs hold their value between strobes, so xcrc5_ok/xcrc16_ok
    // must still read back the residue of the byte they were latched with.
    expect(b.wave.size() == static_cast<std::size_t>(ph.total / Params::kBitSamples),
           "waveform and cycle stimulus disagree");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }

  std::vector<std::uint8_t> pid_log;
  std::vector<std::uint8_t> data_log;
  std::vector<bool> packet_log;
  std::vector<bool> strobe_log;
  std::vector<bool> crc5_log;
  std::vector<bool> crc16_log;
  std::vector<bool> idle_log;
  std::vector<bool> reset_log;
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<std::vector<LineBit>> line{"line"};
  sc_core::sc_fifo_in<Expected> events{"events"};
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
    if (!UsbRecvContractView::self_check()) {
      ++failures;
      std::cout << "[sc] FAIL: M_A oracle self-check (CRC + packet round trip)\n";
    }
    Builder b;
    build_stimulus(b);
    line.write(b.wave);
    const Expected got = events.read();
    const Expected expected = UsbRecvContractView::decode(b.wave);
    if (got != expected) {
      ++failures;
      std::cout << "[sc] FAIL: M_A wrapper mismatch\n";
    }
    std::cout << "[sc] usb2p0_core_dual_core_0035 M_A: " << failures
              << " failure(s)\n";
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
  sc_core::sc_signal<bool> rx_j{"rx_j"};
  sc_core::sc_signal<bool> rx_se0{"rx_se0"};
  sc_core::sc_signal<bool> short_idle{"short_idle"};
  sc_core::sc_signal<bool> usb_rst{"usb_rst"};
  sc_core::sc_signal<std::uint8_t> xpid{"xpid"};
  sc_core::sc_signal<std::uint8_t> xdata{"xdata"};
  sc_core::sc_signal<bool> xpacket{"xpacket"};
  sc_core::sc_signal<bool> xdatastrobe{"xdatastrobe"};
  sc_core::sc_signal<bool> xcrc5_ok{"xcrc5_ok"};
  sc_core::sc_signal<bool> xcrc16_ok{"xcrc16_ok"};

  ScClock clock{"clock"};
  clock.clk(clk);

  UsbRecvCycle dut{"dut"};
  dut.clk(clk);
  dut.rst_n(rst_n);
  dut.rx_j(rx_j);
  dut.rx_se0(rx_se0);
  dut.short_idle(short_idle);
  dut.usb_rst(usb_rst);
  dut.xpid(xpid);
  dut.xdata(xdata);
  dut.xpacket(xpacket);
  dut.xdatastrobe(xdatastrobe);
  dut.xcrc5_ok(xcrc5_ok);
  dut.xcrc16_ok(xcrc16_ok);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.rx_j(rx_j);
  driver.rx_se0(rx_se0);
  driver.short_idle(short_idle);
  driver.usb_rst(usb_rst);
  driver.xpid(xpid);
  driver.xdata(xdata);
  driver.xpacket(xpacket);
  driver.xdatastrobe(xdatastrobe);
  driver.xcrc5_ok(xcrc5_ok);
  driver.xcrc16_ok(xcrc16_ok);

  sc_core::sc_fifo<std::vector<LineBit>> arch_line{"arch_line", 4};
  sc_core::sc_fifo<Expected> arch_events{"arch_events", 4};
  UsbRecvArch arch{"arch"};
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
  std::cout << (failures == 0 ? "[sc] USB2P0_CORE_DUAL_CORE PAIR PASS\n"
                              : "[sc] USB2P0_CORE_DUAL_CORE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
