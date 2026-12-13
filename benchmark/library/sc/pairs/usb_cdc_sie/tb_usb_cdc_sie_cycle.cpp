// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// Testbench for the usb_cdc_sie companion pair (RTL module sie).
//
// The stimulus is a USB full-speed line waveform at the packet level, built by
// M_A (sync / PID / token field / CRC5 / data bytes / CRC16 / EOP) and driven
// onto dp_rx_i/dn_rx_i one bit per BIT_SAMPLES clk_i cycles. The SIE's own
// transmit waveform is captured per clk_gate_i period and decoded by M_A, so
// the protocol is checked in both directions against the oracle rather than
// against M_P itself.
//
// Covered: reset, the attach timeline (the RTL needs ~197k gated steps before
// phy_rx leaves ST_ENABLED), a SETUP token + DATA0 setup packet (setup_o, the
// eight bytes on out_data_o/out_ready_o, the ACK the SIE transmits), an OUT
// token + DATA0 packet, an IN token (the DATA0 the SIE transmits, with a
// payload and a CRC16 that M_A decodes), a corrupted CRC16 (out_err_o), a SOF
// token (frame_o) and a bus reset (bus_reset_o).
//
// The attach phase drives clk_gate_i every cycle (the RTL's attach counter is
// only gated by clk_gate_i, and nothing else is happening on the bus) so the
// co-simulation stays short; the packet phase uses the contract's one pulse per
// BIT_SAMPLES cycles.
#include <systemc>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "usb_cdc_sie_arch.h"
#include "usb_cdc_sie_cycle.h"

using cbb_sc::ScClock;
using cbb_sc::usb_cdc_sie::LineBit;
using cbb_sc::usb_cdc_sie::Packet;
using cbb_sc::usb_cdc_sie::Params;
using cbb_sc::usb_cdc_sie::SieArch;
using cbb_sc::usb_cdc_sie::SieContractView;
using cbb_sc::usb_cdc_sie::SieCycle;

namespace {

constexpr int kBitSamples = Params::kBitSamples;
constexpr int kResetCycles = 3;
// The RTL's attach state machine needs 197378 clk_gate_i pulses.
constexpr int kAttachCycles = 197378 + 2000;
constexpr int kIdleBits = 6;

struct Stim {
  bool rst_n = true;
  bool gate = false;
  bool usb_en = true;
  bool detach = false;
  bool stall = false;
  bool out_nak = false;
  bool in_valid = false;
  std::uint64_t in_data = 0;
  bool in_zlp = false;
  bool in_nak = false;
  std::uint64_t addr = 0;
  std::uint64_t in_bulk = 0x0002;
  std::uint64_t out_bulk = 0x0002;
  std::uint64_t in_int = 0x0004;
  std::uint64_t out_int = 0;
  std::uint64_t in_iso = 0;
  std::uint64_t out_iso = 0;
  std::uint64_t in_tog = 0;
  std::uint64_t out_tog = 0;
  bool dp = true;
  bool dn = false;
};

struct Obs {
  std::uint64_t frame = 0;
  bool bus_reset = false;
  std::uint64_t endp = 0;
  std::uint64_t out_data = 0;
  bool out_valid = false;
  bool out_err = false;
  bool setup = false;
  bool out_ready = false;
  bool in_req = false;
  bool in_ready = false;
  bool in_data_ack = false;
  bool dp_pu = false;
  bool tx_en = false;
  bool dp_tx = false;
  bool dn_tx = false;
};

struct DoneFlags {
  bool driver = false;
  bool arch = false;
};

const std::vector<std::uint64_t> kSetupBytes = {0x80, 0x06, 0x00, 0x01, 0x00, 0x00, 0x12, 0x00};
const std::vector<std::uint64_t> kOutBytes = {0x11, 0x22, 0x33, 0x44};
const std::vector<std::uint64_t> kBadBytes = {0x55, 0x66};
const std::uint64_t kInByte = 0x5A;
const std::uint64_t kSofFrame = 0x23;  // 11-bit frame field: the token's 7-bit addr
// Where in the IN window the endpoint offers its byte (open-loop: the token
// takes ~30 bit periods to arrive before the SIE starts transmitting).
constexpr int kInOfferOffset = 0;
constexpr int kInOfferLen = 101;  // the whole IN window

// Phase boundaries, in gate pulses of the packet phase.
struct Plan {
  std::vector<LineBit> wave;  // one entry per gate pulse
  int setup_start = 0, setup_end = 0;
  int out_start = 0, out_end = 0;
  int in_start = 0, in_end = 0;
  int bad_start = 0, bad_end = 0;
  int sof_start = 0, sof_end = 0;
  int se0_start = 0, se0_end = 0;
};

void idle(std::vector<LineBit>& w, int n) {
  for (int i = 0; i < n; ++i) {
    w.push_back(LineBit{true, false});
  }
}

void append(std::vector<LineBit>& w, const std::vector<LineBit>& bits) {
  w.insert(w.end(), bits.begin(), bits.end());
}

Plan build_plan() {
  Plan p;
  idle(p.wave, kIdleBits);

  p.setup_start = static_cast<int>(p.wave.size());
  append(p.wave, SieContractView::token(Params::kPidSetup, 0, 0));
  idle(p.wave, 2);
  append(p.wave, SieContractView::data_packet(Params::kPidData0, kSetupBytes));
  idle(p.wave, kIdleBits + 30);  // room for the SIE's ACK
  p.setup_end = static_cast<int>(p.wave.size());

  p.out_start = static_cast<int>(p.wave.size());
  append(p.wave, SieContractView::token(Params::kPidOut, 0, 0));
  idle(p.wave, 2);
  append(p.wave, SieContractView::data_packet(Params::kPidData0, kOutBytes));
  idle(p.wave, kIdleBits + 30);
  p.out_end = static_cast<int>(p.wave.size());

  p.in_start = static_cast<int>(p.wave.size());
  append(p.wave, SieContractView::token(Params::kPidIn, 0, 0));
  idle(p.wave, kIdleBits + 60);  // room for the DATA0 the SIE transmits
  p.in_end = static_cast<int>(p.wave.size());

  p.bad_start = static_cast<int>(p.wave.size());
  append(p.wave, SieContractView::token(Params::kPidOut, 0, 0));
  idle(p.wave, 2);
  append(p.wave, SieContractView::data_packet_bad_crc(Params::kPidData0, kBadBytes));
  idle(p.wave, kIdleBits + 30);
  p.bad_end = static_cast<int>(p.wave.size());

  p.sof_start = static_cast<int>(p.wave.size());
  append(p.wave, SieContractView::token(Params::kPidSof, kSofFrame, 0));
  idle(p.wave, kIdleBits + 10);
  p.sof_end = static_cast<int>(p.wave.size());

  p.se0_start = static_cast<int>(p.wave.size());
  for (int i = 0; i < 120; ++i) {
    p.wave.push_back(LineBit{false, false});  // SE0 long enough for a bus reset
  }
  p.se0_end = static_cast<int>(p.wave.size());
  idle(p.wave, 20);
  return p;
}

}  // namespace

SC_MODULE(CycleDriver) {
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_out<bool> rst_n{"rst_n"};
  sc_core::sc_out<bool> gate{"gate"};
  sc_core::sc_out<bool> usb_en{"usb_en"};
  sc_core::sc_out<bool> detach{"detach"};
  sc_core::sc_out<bool> stall{"stall"};
  sc_core::sc_out<bool> out_nak{"out_nak"};
  sc_core::sc_out<bool> in_valid{"in_valid"};
  sc_core::sc_out<std::uint64_t> in_data{"in_data"};
  sc_core::sc_out<bool> in_zlp{"in_zlp"};
  sc_core::sc_out<bool> in_nak{"in_nak"};
  sc_core::sc_out<std::uint64_t> addr{"addr"};
  sc_core::sc_out<std::uint64_t> in_bulk{"in_bulk"};
  sc_core::sc_out<std::uint64_t> out_bulk{"out_bulk"};
  sc_core::sc_out<std::uint64_t> in_int{"in_int"};
  sc_core::sc_out<std::uint64_t> out_int{"out_int"};
  sc_core::sc_out<std::uint64_t> in_iso{"in_iso"};
  sc_core::sc_out<std::uint64_t> out_iso{"out_iso"};
  sc_core::sc_out<std::uint64_t> in_tog{"in_tog"};
  sc_core::sc_out<std::uint64_t> out_tog{"out_tog"};
  sc_core::sc_out<bool> dp{"dp"};
  sc_core::sc_out<bool> dn{"dn"};

  sc_core::sc_in<std::uint64_t> frame{"frame"};
  sc_core::sc_in<bool> bus_reset{"bus_reset"};
  sc_core::sc_in<std::uint64_t> endp{"endp"};
  sc_core::sc_in<std::uint64_t> out_data{"out_data"};
  sc_core::sc_in<bool> out_valid{"out_valid"};
  sc_core::sc_in<bool> out_err{"out_err"};
  sc_core::sc_in<bool> setup{"setup"};
  sc_core::sc_in<bool> out_ready{"out_ready"};
  sc_core::sc_in<bool> in_req{"in_req"};
  sc_core::sc_in<bool> in_ready{"in_ready"};
  sc_core::sc_in<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_in<bool> dp_pu{"dp_pu"};
  sc_core::sc_in<bool> tx_en{"tx_en"};
  sc_core::sc_in<bool> dp_tx{"dp_tx"};
  sc_core::sc_in<bool> dn_tx{"dn_tx"};

  int packet_offset_ = 0;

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
    usb_en.write(s.usb_en);
    detach.write(s.detach);
    stall.write(s.stall);
    out_nak.write(s.out_nak);
    in_valid.write(s.in_valid);
    in_data.write(s.in_data);
    in_zlp.write(s.in_zlp);
    in_nak.write(s.in_nak);
    addr.write(s.addr);
    in_bulk.write(s.in_bulk);
    out_bulk.write(s.out_bulk);
    in_int.write(s.in_int);
    out_int.write(s.out_int);
    in_iso.write(s.in_iso);
    out_iso.write(s.out_iso);
    in_tog.write(s.in_tog);
    out_tog.write(s.out_tog);
    dp.write(s.dp);
    dn.write(s.dn);
  }

  Obs read_obs() {
    Obs o;
    o.frame = frame.read() & 0x7FF;
    o.bus_reset = bus_reset.read();
    o.endp = endp.read() & 0xF;
    o.out_data = out_data.read() & 0xFF;
    o.out_valid = out_valid.read();
    o.out_err = out_err.read();
    o.setup = setup.read();
    o.out_ready = out_ready.read();
    o.in_req = in_req.read();
    o.in_ready = in_ready.read();
    o.in_data_ack = in_data_ack.read();
    o.dp_pu = dp_pu.read();
    o.tx_en = tx_en.read();
    o.dp_tx = dp_tx.read();
    o.dn_tx = dn_tx.read();
    return o;
  }

  void run() {
    const Plan plan = build_plan();
    self_check();

    std::vector<Stim> stim;
    build_stimulus(plan, stim);

    std::vector<Obs> obs;
    std::vector<std::pair<int, std::uint64_t>> consumed;  // (cycle index, byte)
    std::vector<std::vector<LineBit>> tx_packets;
    std::vector<LineBit> cur_tx;
    bool was_tx = false;

    // The drive loop mirrors the co-simulation harness exactly: the first
    // stimulus entry is applied at the first clk negedge, and the observation
    // for entry k is taken 1 ns after the following posedge. That makes obs[k]
    // the value the RTL harness records for its cycle k by construction.
    wait(clk.negedge_event());
    for (std::size_t k = 0; k < stim.size(); ++k) {
      drive(stim[k]);
      wait(clk.posedge_event());
      wait(sc_core::sc_time(1, sc_core::SC_NS));
      obs.push_back(read_obs());

      if (k > 0) {
        const Obs& pre = obs[k - 1];  // the value held just before this posedge
        if (stim[k].gate && pre.out_valid && pre.out_ready) {
          consumed.push_back({static_cast<int>(k), pre.out_data});
        }
        if (stim[k].gate) {
          // The PHY drives the line after the gated edge, so the emitted bit is
          // the post-edge line state.
          const Obs& cur = obs[k];
          if (cur.tx_en) {
            cur_tx.push_back(LineBit{cur.dp_tx, cur.dn_tx});
            was_tx = true;
          } else if (was_tx) {
            tx_packets.push_back(cur_tx);
            cur_tx.clear();
            was_tx = false;
          }
        }
      }
      if (k + 1 < stim.size()) {
        wait(clk.negedge_event());
      }
    }
    if (was_tx && !cur_tx.empty()) {
      tx_packets.push_back(cur_tx);
    }

    dump(stim, obs);
    check_protocol(plan, stim, obs, consumed, tx_packets);

    std::cout << "[sc] usb_cdc_sie M_P: " << failures << " failure(s)\n";
    done->driver = true;
    done_event->notify();
  }

  // Open-loop stimulus: reset, the attach timeline, then one line bit per
  // BIT_SAMPLES cycles (clk_gate_i high on the first cycle of each bit).
  void build_stimulus(const Plan& plan, std::vector<Stim>& stim) {
    for (int i = 0; i < kResetCycles; ++i) {
      Stim s;
      s.rst_n = false;
      s.gate = false;
      stim.push_back(s);
    }
    for (int i = 0; i < kAttachCycles; ++i) {
      Stim s;
      s.rst_n = true;
      s.gate = true;
      stim.push_back(s);
    }
    packet_offset_ = static_cast<int>(stim.size());
    for (std::size_t b = 0; b < plan.wave.size(); ++b) {
      for (int j = 0; j < kBitSamples; ++j) {
        Stim s;
        s.rst_n = true;
        s.gate = (j == 0);
        s.dp = plan.wave[b].dp;
        s.dn = plan.wave[b].dn;
        // The IN endpoint offers exactly one byte, in the window where the SIE
        // asks for it (one byte per IN transaction), then lets in_valid drop so
        // the packet ends with a single-byte payload.
        const int g = static_cast<int>(b);
        if (g >= plan.in_start + kInOfferOffset && g < plan.in_start + kInOfferLen) {
          s.in_valid = true;
          s.in_data = kInByte;
        }
        stim.push_back(s);
      }
    }
    for (int j = 0; j < 64; ++j) {  // idle tail
      Stim s;
      s.rst_n = true;
      s.gate = (j % kBitSamples == 0);
      stim.push_back(s);
    }
  }

  // M_A self-check: the independent CRC formulations must agree.
  void self_check() {
    for (std::uint64_t f = 0; f < 0x7FF; f += 37) {
      expect(SieContractView::crc5(f) == SieContractView::crc5_long_division(f),
             "M_A CRC5 formulations disagree on field " + std::to_string(f));
    }
    for (const auto& p : {kSetupBytes, kOutBytes, kBadBytes}) {
      const std::vector<std::uint64_t> c = SieContractView::crc16_bytes(p);
      expect(SieContractView::crc16_ok(p, c[0] | (c[1] << 8)),
             "M_A CRC16 residue check rejects its own CRC");
    }
    const std::uint64_t bad = SieContractView::crc16_bytes(kBadBytes)[0];
    expect(!SieContractView::crc16_ok(kBadBytes, (bad ^ 0xFF) & 0xFF),
           "M_A CRC16 residue check accepts a corrupted CRC");
  }

  void dump(const std::vector<Stim>& stim, const std::vector<Obs>& obs) {
    std::ofstream sf(stim_path);
    sf << "# cycles=" << stim.size() << " bit_samples=" << kBitSamples << "\n";
    for (const Stim& s : stim) {
      char line[256];
      std::snprintf(line, sizeof(line),
                    "%d %d %d %d %d %d %d %02llx %d %d %02llx %04llx %04llx %04llx %04llx %04llx %04llx %04llx %04llx %d %d\n",
                    s.rst_n ? 1 : 0, s.gate ? 1 : 0, s.usb_en ? 1 : 0, s.detach ? 1 : 0,
                    s.stall ? 1 : 0, s.out_nak ? 1 : 0, s.in_valid ? 1 : 0,
                    static_cast<unsigned long long>(s.in_data), s.in_zlp ? 1 : 0,
                    s.in_nak ? 1 : 0, static_cast<unsigned long long>(s.addr),
                    static_cast<unsigned long long>(s.in_bulk),
                    static_cast<unsigned long long>(s.out_bulk),
                    static_cast<unsigned long long>(s.in_int),
                    static_cast<unsigned long long>(s.out_int),
                    static_cast<unsigned long long>(s.in_iso),
                    static_cast<unsigned long long>(s.out_iso),
                    static_cast<unsigned long long>(s.in_tog),
                    static_cast<unsigned long long>(s.out_tog), s.dp ? 1 : 0, s.dn ? 1 : 0);
      sf << line;
    }
    std::ofstream of(out_path);
    of << "# cycles=" << obs.size() << "\n";
    for (const Obs& o : obs) {
      char line[256];
      std::snprintf(line, sizeof(line), "%03llx %d %01llx %02llx %d %d %d %d %d %d %d %d %d %d %d\n",
                    static_cast<unsigned long long>(o.frame), o.bus_reset ? 1 : 0,
                    static_cast<unsigned long long>(o.endp),
                    static_cast<unsigned long long>(o.out_data), o.out_valid ? 1 : 0,
                    o.out_err ? 1 : 0, o.setup ? 1 : 0, o.out_ready ? 1 : 0,
                    o.in_req ? 1 : 0, o.in_ready ? 1 : 0, o.in_data_ack ? 1 : 0,
                    o.dp_pu ? 1 : 0, o.tx_en ? 1 : 0, o.dp_tx ? 1 : 0, o.dn_tx ? 1 : 0);
      of << line;
    }
  }

  void check_protocol(const Plan& plan, const std::vector<Stim>& stim,
                      const std::vector<Obs>& obs,
                      const std::vector<std::pair<int, std::uint64_t>>& consumed,
                      const std::vector<std::vector<LineBit>>& tx_packets) {
    const int off = packet_offset_;
    std::vector<std::uint64_t> setup_rx, out_rx;
    for (const auto& c : consumed) {
      const int gate = (c.first - off) / kBitSamples;
      if (gate >= plan.setup_start && gate < plan.setup_end) {
        setup_rx.push_back(c.second);
      } else if (gate >= plan.out_start && gate < plan.out_end) {
        out_rx.push_back(c.second);
      }
    }
    expect(setup_rx == kSetupBytes, "SETUP payload not delivered to the OUT endpoint");
    expect(out_rx == kOutBytes, "OUT payload not delivered to the OUT endpoint");

    bool saw_setup = false;
    bool saw_out_err = false;
    bool saw_bus_reset = false;
    std::uint64_t frame_seen = 0;
    for (std::size_t i = 1; i < obs.size(); ++i) {
      const int gate = (static_cast<int>(i) - off) / kBitSamples;
      if (gate >= plan.setup_start && gate < plan.setup_end && obs[i].setup) {
        saw_setup = true;
      }
      if (obs[i].out_err) {
        saw_out_err = true;
      }
      if (gate >= plan.sof_start && gate < plan.se0_start) {
        frame_seen = obs[i].frame;
      }
      if (gate >= plan.se0_start && gate < plan.se0_end + 20 && obs[i].bus_reset) {
        saw_bus_reset = true;
      }
    }
    expect(saw_setup, "setup_o never asserted during the SETUP transaction");
    expect(saw_out_err, "out_err_o never asserted for a bad packet");
    expect(frame_seen == kSofFrame,
           "frame_o did not latch the SOF frame number (got " +
               std::to_string(frame_seen) + ")");
    expect(saw_bus_reset, "bus_reset_o never asserted while SE0 was held");

    bool saw_ack = false;
    bool saw_data0 = false;
    for (const auto& wave : tx_packets) {
      const Packet p = SieContractView::decode(wave);
      if (!p.valid) {
        continue;
      }
      if (p.pid == Params::kPidAck) {
        saw_ack = true;
      }
      if (p.pid == Params::kPidData0 || p.pid == Params::kPidData1) {
        expect(p.crc_ok, "the SIE transmitted a data packet with a bad CRC16");
        // The endpoint holds in_valid_i high for the whole window, so the SIE
        // is free to pack several copies of the offered byte into one packet.
        bool all_offered = !p.payload.empty();
        for (std::uint64_t b : p.payload) {
          all_offered = all_offered && (b == kInByte);
        }
        if (all_offered) {
          saw_data0 = true;
        }
        expect(all_offered, "the SIE transmitted a payload the endpoint never offered");
      }
    }
    expect(saw_ack, "the SIE never transmitted an ACK handshake");
    expect(saw_data0, "the SIE did not transmit the IN payload the endpoint offered");
    expect(!tx_packets.empty(), "the SIE never drove the bus");
  }

  void expect(bool ok, const std::string& what) {
    if (!ok) {
      ++failures;
      std::cout << "[sc] FAIL: " << what << "\n";
    }
  }
};

SC_MODULE(ArchCheck) {
  sc_core::sc_fifo_out<std::vector<LineBit>> req{"req"};
  sc_core::sc_fifo_in<Packet> rsp{"rsp"};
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
    // Round-trip M_A's own encoder through its decoder, for tokens and data.
    const std::vector<std::vector<LineBit>> waves = {
        SieContractView::token(Params::kPidSetup, 0, 0),
        SieContractView::token(Params::kPidIn, 0x2A, 1),
        SieContractView::token(Params::kPidSof, 0x123, 0),
        SieContractView::data_packet(Params::kPidData0, kSetupBytes),
        SieContractView::data_packet(Params::kPidData1, kOutBytes),
        SieContractView::handshake(Params::kPidAck),
    };
    for (const auto& w : waves) {
      req.write(w);
      const Packet got = rsp.read();
      const Packet want = SieContractView::decode(w);
      if (!got.valid || !got.crc_ok || got.pid != want.pid) {
        ++failures;
        std::cout << "[sc] FAIL: M_A round-trip failed for " << want << "\n";
      }
    }
    std::cout << "[sc] usb_cdc_sie M_A: " << failures << " failure(s)\n";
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
  sc_core::sc_signal<bool> usb_en{"usb_en"};
  sc_core::sc_signal<bool> detach{"detach"};
  sc_core::sc_signal<bool> stall{"stall"};
  sc_core::sc_signal<bool> out_nak{"out_nak"};
  sc_core::sc_signal<bool> in_valid{"in_valid"};
  sc_core::sc_signal<std::uint64_t> in_data{"in_data"};
  sc_core::sc_signal<bool> in_zlp{"in_zlp"};
  sc_core::sc_signal<bool> in_nak{"in_nak"};
  sc_core::sc_signal<std::uint64_t> addr{"addr"};
  sc_core::sc_signal<std::uint64_t> in_bulk{"in_bulk"};
  sc_core::sc_signal<std::uint64_t> out_bulk{"out_bulk"};
  sc_core::sc_signal<std::uint64_t> in_int{"in_int"};
  sc_core::sc_signal<std::uint64_t> out_int{"out_int"};
  sc_core::sc_signal<std::uint64_t> in_iso{"in_iso"};
  sc_core::sc_signal<std::uint64_t> out_iso{"out_iso"};
  sc_core::sc_signal<std::uint64_t> in_tog{"in_tog"};
  sc_core::sc_signal<std::uint64_t> out_tog{"out_tog"};
  sc_core::sc_signal<bool> dp{"dp"};
  sc_core::sc_signal<bool> dn{"dn"};
  sc_core::sc_signal<std::uint64_t> frame{"frame"};
  sc_core::sc_signal<bool> bus_reset{"bus_reset"};
  sc_core::sc_signal<std::uint64_t> endp{"endp"};
  sc_core::sc_signal<std::uint64_t> out_data{"out_data"};
  sc_core::sc_signal<bool> out_valid{"out_valid"};
  sc_core::sc_signal<bool> out_err{"out_err"};
  sc_core::sc_signal<bool> setup{"setup"};
  sc_core::sc_signal<bool> out_ready{"out_ready"};
  sc_core::sc_signal<bool> in_req{"in_req"};
  sc_core::sc_signal<bool> in_ready{"in_ready"};
  sc_core::sc_signal<bool> in_data_ack{"in_data_ack"};
  sc_core::sc_signal<bool> dp_pu{"dp_pu"};
  sc_core::sc_signal<bool> tx_en{"tx_en"};
  sc_core::sc_signal<bool> dp_tx{"dp_tx"};
  sc_core::sc_signal<bool> dn_tx{"dn_tx"};

  ScClock clock{"clock"};
  clock.clk(clk);

  SieCycle dut{"dut"};
  dut.clk(clk);
  dut.rstn_i(rst_n);
  dut.clk_gate_i(gate);
  dut.frame_o(frame);
  dut.bus_reset_o(bus_reset);
  dut.endp_o(endp);
  dut.stall_i(stall);
  dut.out_data_o(out_data);
  dut.out_valid_o(out_valid);
  dut.out_err_o(out_err);
  dut.setup_o(setup);
  dut.out_ready_o(out_ready);
  dut.out_nak_i(out_nak);
  dut.in_req_o(in_req);
  dut.in_ready_o(in_ready);
  dut.in_data_ack_o(in_data_ack);
  dut.in_valid_i(in_valid);
  dut.in_data_i(in_data);
  dut.in_zlp_i(in_zlp);
  dut.in_nak_i(in_nak);
  dut.usb_en_i(usb_en);
  dut.usb_detach_i(detach);
  dut.addr_i(addr);
  dut.in_bulk_endps_i(in_bulk);
  dut.out_bulk_endps_i(out_bulk);
  dut.in_int_endps_i(in_int);
  dut.out_int_endps_i(out_int);
  dut.in_iso_endps_i(in_iso);
  dut.out_iso_endps_i(out_iso);
  dut.in_toggle_reset_i(in_tog);
  dut.out_toggle_reset_i(out_tog);
  dut.dp_pu_o(dp_pu);
  dut.tx_en_o(tx_en);
  dut.dp_tx_o(dp_tx);
  dut.dn_tx_o(dn_tx);
  dut.dp_rx_i(dp);
  dut.dn_rx_i(dn);

  DoneFlags done_flags;
  sc_core::sc_event done_event;

  CycleDriver driver{"driver", "build/stim.txt", "build/sc_out.txt"};
  driver.done = &done_flags;
  driver.done_event = &done_event;
  driver.clk(clk);
  driver.rst_n(rst_n);
  driver.gate(gate);
  driver.usb_en(usb_en);
  driver.detach(detach);
  driver.stall(stall);
  driver.out_nak(out_nak);
  driver.in_valid(in_valid);
  driver.in_data(in_data);
  driver.in_zlp(in_zlp);
  driver.in_nak(in_nak);
  driver.addr(addr);
  driver.in_bulk(in_bulk);
  driver.out_bulk(out_bulk);
  driver.in_int(in_int);
  driver.out_int(out_int);
  driver.in_iso(in_iso);
  driver.out_iso(out_iso);
  driver.in_tog(in_tog);
  driver.out_tog(out_tog);
  driver.dp(dp);
  driver.dn(dn);
  driver.frame(frame);
  driver.bus_reset(bus_reset);
  driver.endp(endp);
  driver.out_data(out_data);
  driver.out_valid(out_valid);
  driver.out_err(out_err);
  driver.setup(setup);
  driver.out_ready(out_ready);
  driver.in_req(in_req);
  driver.in_ready(in_ready);
  driver.in_data_ack(in_data_ack);
  driver.dp_pu(dp_pu);
  driver.tx_en(tx_en);
  driver.dp_tx(dp_tx);
  driver.dn_tx(dn_tx);

  sc_core::sc_fifo<std::vector<LineBit>> arch_req{"arch_req", 4};
  sc_core::sc_fifo<Packet> arch_rsp{"arch_rsp", 4};
  SieArch arch{"arch"};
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
  std::cout << (failures == 0 ? "[sc] USB_CDC_SIE PAIR PASS\n"
                              : "[sc] USB_CDC_SIE PAIR FAIL\n");
  return failures == 0 ? 0 : 1;
}
