// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_phy_rx` (RTL module phy_rx).
//
// RTL:      benchmark/library/rtl/usb_cdc_phy_rx.v
// Contract: none; the RTL is the source of truth.
//
// Architecture-level companion: the contract view is the PACKET, not the cycle.
// `encode_packet()` builds the USB full-speed line waveform a transmitter must
// produce (sync 00000001, NRZI data LSB first with a stuff bit after six
// consecutive ones, EOP = SE0 SE0 J); `decode()` is an independent bit-level
// USB receiver that turns a line waveform back into the event stream the PHY
// must report (received bytes, EOP, error). M_P owns the FSM, the clk_gate_i
// gating and the sample_clk sampling; this file never looks at a cycle.
//
// Line state convention matches the RTL: (dp,dn) = (1,0) is J, (0,1) is K,
// (0,0) is SE0, (1,1) is SE1.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_phy_rx_params.h"

namespace cbb_sc {
namespace usb_cdc_phy_rx {

struct LineBit {
  bool dp = true;
  bool dn = false;
};

inline LineState state_of(const LineBit& b) {
  if (b.dp && !b.dn) return kDj;
  if (!b.dp && b.dn) return kDk;
  if (!b.dp && !b.dn) return kSe0;
  return kSe1;
}

inline std::ostream& operator<<(std::ostream& os, const LineBit& bit) {
  return os << "LineBit{dp=" << bit.dp << ",dn=" << bit.dn << "}";
}

inline std::ostream& operator<<(std::ostream& os, const std::vector<LineBit>& bits) {
  os << "Waveform{";
  for (const LineBit& b : bits) {
    os << (b.dp && !b.dn ? 'J' : (!b.dp && b.dn ? 'K' : (b.dp ? '1' : '0')));
  }
  return os << "}";
}

enum EventKind : std::uint8_t { kByte = 0, kEop = 1, kErr = 2 };

struct Event {
  EventKind kind = kEop;
  std::uint8_t data = 0;
};

inline bool operator==(const Event& a, const Event& b) {
  return a.kind == b.kind && a.data == b.data;
}
inline bool operator!=(const Event& a, const Event& b) { return !(a == b); }

inline std::ostream& operator<<(std::ostream& os, const Event& e) {
  switch (e.kind) {
    case kByte: return os << "Byte(0x" << std::hex << static_cast<int>(e.data) << std::dec << ")";
    case kEop: return os << "Eop";
    default: return os << "Err";
  }
}

inline std::ostream& operator<<(std::ostream& os, const std::vector<Event>& ev) {
  os << "[";
  for (std::size_t i = 0; i < ev.size(); ++i) {
    os << (i ? ", " : "") << ev[i];
  }
  return os << "]";
}

// Contract-level functional view, usable without a simulation kernel.
struct PhyRxContractView {
  // Transmitter side: packet bytes -> line waveform (USB2.0 7.1.9/7.1.10).
  // Assumes the line idles in J. The run-length counter starts at one after
  // the sync field, because the sync's trailing one is counted as part of the
  // run -- this is what the RTL does (see contract_deviations in pair.json)
  // and what the usb_cdc_phy_tx pair does, so a byte whose first bit is one is
  // stuffed after five data ones.
  static std::vector<LineBit> encode_packet(const std::vector<std::uint64_t>& bytes) {
    std::vector<LineBit> out;
    bool level = true;  // idle J
    // Sync field 00000001: seven zero bits (transitions) then a one (hold).
    for (int i = 0; i < 7; ++i) {
      level = !level;
      out.push_back(LineBit{level, !level});
    }
    out.push_back(LineBit{level, !level});
    int ones = 1;
    for (std::uint64_t byte : bytes) {
      for (int i = 0; i < 8; ++i) {
        const bool bit = ((byte >> i) & 1u) != 0;
        if (ones == 6) {  // stuff bit: a forced transition, consumes no data bit
          level = !level;
          out.push_back(LineBit{level, !level});
          ones = 0;
        }
        if (!bit) {
          level = !level;
        }
        out.push_back(LineBit{level, !level});
        ones = bit ? ones + 1 : 0;
      }
    }
    // EOP: SE0 for two bit times, then the J that ends the packet.
    out.push_back(LineBit{false, false});
    out.push_back(LineBit{false, false});
    out.push_back(LineBit{true, false});
    return out;
  }

  // Receiver side: line waveform -> decoded events, straight from the USB
  // rules. Mirrors the RTL's bit-level behaviour (it is the oracle M_P is
  // checked against), but it works on bit periods, not on clk cycles.
  static std::vector<Event> decode(const std::vector<LineBit>& bits) {
    enum { kIdle = 0, kSync = 1, kData = 2, kEopS = 3, kErrS = 4 };
    std::vector<Event> ev;
    int state = kIdle;
    std::uint16_t sr = 0x100;  // {start marker, 8 shifted bits}
    int stuff = 0;
    int prev = -1;
    for (const LineBit& b : bits) {
      const int cur = state_of(b);
      switch (state) {
        case kIdle:
          if (prev == kDj && cur == kDk) state = kSync;  // J->K: start of sync
          break;
        case kSync:
          if (cur == kSe1 || cur == kSe0) {
            state = kIdle;
          } else if (prev == cur) {  // the sync's trailing one, held
            if (((sr >> 3) & 0x3F) == 0 && cur == kDk) {
              state = kData;
              stuff = 1;
              sr = 0x100;
            } else {
              state = kIdle;
            }
          } else {
            sr = static_cast<std::uint16_t>((sr >> 1) & 0xFF);
          }
          break;
        case kData:
          if (cur == kSe1) {
            state = kErrS;
          } else if (cur == kSe0) {
            if (sr == 0x180) {
              state = kEopS;
            } else if ((sr & 1) != 0 && stuff != 6) {
              ev.push_back(Event{kByte, static_cast<std::uint8_t>((sr >> 1) & 0xFF)});
              sr = 0x180;
            } else {
              state = kErrS;
            }
          } else if (prev == kSe0) {
            state = kErrS;
          } else if (stuff == 6) {
            if (prev == cur) {
              state = kErrS;  // missing stuff bit
            } else {
              stuff = 0;  // the stuff bit resets the run counter
            }
          } else {
            std::uint16_t srd;
            if (prev == cur) {  // one bit
              srd = static_cast<std::uint16_t>(0x100 | ((sr >> 1) & 0xFF));
              stuff = (stuff + 1) & 7;
            } else {  // zero bit
              srd = static_cast<std::uint16_t>((sr >> 1) & 0xFF);
              stuff = 0;
            }
            if ((sr & 1) != 0) {  // start marker reached bit 0: byte complete
              ev.push_back(Event{kByte, static_cast<std::uint8_t>((sr >> 1) & 0xFF)});
              srd = static_cast<std::uint16_t>((srd & 0x100) | 0x80);
            }
            sr = srd;
          }
          break;
        case kEopS:
          if (cur == kDj) {
            ev.push_back(Event{kEop, 0});
            state = kIdle;
          } else {
            state = kErrS;
          }
          break;
        default:
          ev.push_back(Event{kErr, 0});
          state = kIdle;
          break;
      }
      prev = cur;
    }
    return ev;
  }

  // Self-check of the oracle: encode/decode must round-trip a packet.
  static bool self_check() {
    const std::vector<std::vector<std::uint64_t>> packets = {
        {0xFFu, 0x3Fu, 0x7Eu, 0x01u},  // first bit is one: sync-boundary run
        {0x7Eu, 0x55u, 0x00u},
        {0x55u},
        {0x00u, 0x80u, 0xAAu},
    };
    for (const auto& p : packets) {
      std::vector<LineBit> wave = encode_packet(p);
      // Idle J in front of the packet, as the real driver does.
      wave.insert(wave.begin(), 4, LineBit{true, false});
      const std::vector<Event> ev = decode(wave);
      if (ev.size() != p.size() + 1) return false;
      for (std::size_t i = 0; i < p.size(); ++i) {
        if (ev[i].kind != kByte || ev[i].data != static_cast<std::uint8_t>(p[i])) return false;
      }
      if (ev.back().kind != kEop) return false;
    }
    return true;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
class PhyRxArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<std::vector<LineBit>> line{"line"};
  sc_core::sc_fifo_out<std::vector<Event>> events{"events"};

  SC_HAS_PROCESS(PhyRxArch);
  explicit PhyRxArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const std::vector<LineBit> bits = line.read();
      // One bit period per line bit.
      wait(bits.size() * Params::kBitSamples * sc_core::sc_time(10, sc_core::SC_NS));
      events.write(PhyRxContractView::decode(bits));
    }
  }
};

}  // namespace usb_cdc_phy_rx
}  // namespace cbb_sc
