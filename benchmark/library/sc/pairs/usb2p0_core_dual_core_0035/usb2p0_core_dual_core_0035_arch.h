// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb2p0_core_dual_core_0035`
// (RTL module `usb_recv`, in a multi-module library file).
//
// RTL:      benchmark/library/rtl/usb2p0_core_dual_core_0035.v
// Contract: benchmark/library/contracts/dual_core_0035.json
//
// Architecture-level companion: the contract view is the USB 2.0 PACKET, not
// the cycle. `Encoder` builds the full-speed line waveform a transmitter must
// produce (sync KJKJKJKK, NRZI data LSB first with a stuff bit after six ones,
// EOP = SE0 SE0 J) and `decode()` is an independent bit-level USB receiver
// that turns a line waveform back into the events the RTL must report: the
// PID, the data bytes, and the CRC5/CRC16 residue verdict the RTL latches at
// every byte. M_P owns the cycle behaviour (clk_48 strobes, the multisample
// filters, the two-deep sample delays); this file never looks at a cycle.
//
// The decoder is written from the USB 2.0 chapter 7 rules plus the two frozen
// conventions the RTL actually implements (recorded in pair.json):
//   * the de-stuff run counter carries the sync field's trailing one into the
//     PID, so a PID whose first five bits are one is stuffed after five;
//   * a PID with a bad complement parks the receiver in ST_DONE, which ignores
//     everything (including later sync fields) until the next SE0.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb2p0_core_dual_core_0035_params.h"

namespace cbb_sc {
namespace usb2p0_core_dual_core_0035 {

// One byte the RTL latches, with the PID context and the CRC verdicts.
struct ByteObs {
  std::uint8_t pid = 0;
  std::uint8_t value = 0;
  bool crc5_ok = false;
  bool crc16_ok = false;
};

inline bool operator==(const ByteObs& a, const ByteObs& b) {
  return a.pid == b.pid && a.value == b.value && a.crc5_ok == b.crc5_ok &&
         a.crc16_ok == b.crc16_ok;
}
inline bool operator!=(const ByteObs& a, const ByteObs& b) { return !(a == b); }

inline std::ostream& operator<<(std::ostream& os, const ByteObs& b) {
  return os << "Byte{pid=0x" << std::hex << static_cast<int>(b.pid) << " val=0x"
            << static_cast<int>(b.value) << std::dec << " c5=" << b.crc5_ok
            << " c16=" << b.crc16_ok << "}";
}

// Everything the packet layer predicts for one stimulus waveform.
struct Expected {
  int packets = 0;             // xpacket pulses (PID complement checked out)
  std::vector<ByteObs> bytes;  // one per xdatastrobe pulse, in order
};

inline bool operator==(const Expected& a, const Expected& b) {
  return a.packets == b.packets && a.bytes == b.bytes;
}
inline bool operator!=(const Expected& a, const Expected& b) { return !(a == b); }

inline std::ostream& operator<<(std::ostream& os, const Expected& e) {
  os << "Expected{packets=" << e.packets << ", bytes=[";
  for (std::size_t i = 0; i < e.bytes.size(); ++i) {
    os << (i ? ", " : "") << e.bytes[i];
  }
  return os << "]}";
}

class UsbRecvContractView {
 public:
  // ---- CRC5: G(x) = x^5 + x^2 + 1, transmitted LSB first (USB2.0 7.3.5) ----
  // Bit-serial LFSR, init 0x1F, fed the message LSB first.
  static std::uint64_t crc5_lfsr(std::uint64_t field, int nbits = 11) {
    std::uint64_t crc = 0x1F;
    for (int i = 0; i < nbits; ++i) {
      const bool in = ((field >> i) & 1u) != 0;
      const bool top = ((crc >> 4) & 1u) != 0;
      crc = (crc << 1) & 0x1F;
      if (in != top) {
        crc ^= 0x05;
      }
    }
    return crc & 0x1F;
  }

  // Independent formulation: polynomial long division over GF(2) of the same
  // 11-bit field, R(x) = (0x1F * x^11 + M(x) * x^5) mod G(x), the first
  // transmitted bit being the highest coefficient of M.
  static std::uint64_t crc5_long_division(std::uint64_t field) {
    std::uint64_t msg = 0;
    for (int i = 0; i < 11; ++i) {
      msg = (msg << 1) | ((field >> i) & 1u);
    }
    std::uint64_t reg = (std::uint64_t{0x1F} << 11) ^ (msg << 5);
    for (int i = 15; i >= 5; --i) {
      if (((reg >> i) & 1u) != 0) {
        reg ^= (std::uint64_t{0b100101} << (i - 5));
      }
    }
    return reg & 0x1F;
  }

  // The 5 CRC bits in transmission order (bit 0 transmitted first).
  static std::uint64_t crc5_bits(std::uint64_t field) {
    return (~reverse_bits(crc5_lfsr(field), 5)) & 0x1F;
  }

  // Receiver-side residue: the LFSR over the 11 token bits plus the 5 received
  // CRC bits is 0x0C for a well-formed token (the RTL's xcrc5_ok test).
  static bool crc5_residue_ok(std::uint64_t token16) {
    return crc5_lfsr(token16, 16) == 0x0C;
  }

  // ---- CRC16: G(x) = x^16 + x^15 + x^2 + 1, transmitted LSB first ----
  static std::uint64_t crc16_update(std::uint64_t crc, std::uint64_t byte) {
    for (int i = 0; i <= 7; ++i) {
      const bool in = ((byte >> i) & 1u) != 0;
      const bool top = ((crc >> 15) & 1u) != 0;
      crc = (crc << 1) & 0xFFFF;
      if (in != top) {
        crc ^= 0x8005;
      }
    }
    return crc;
  }

  static std::uint64_t crc16(const std::vector<std::uint64_t>& bytes) {
    std::uint64_t crc = 0xFFFF;
    for (std::uint64_t b : bytes) {
      crc = crc16_update(crc, b & 0xFF);
    }
    return crc;
  }

  // The transmitted CRC16 is the complemented, bit-reversed remainder split
  // into two bytes (bit-reversed byte order: low byte first).
  static std::vector<std::uint64_t> crc16_bytes(const std::vector<std::uint64_t>& bytes) {
    const std::uint64_t t = reverse_bits((~crc16(bytes)) & 0xFFFF, 16);
    return {t & 0xFF, (t >> 8) & 0xFF};
  }

  // Receiver-side residue over payload + received CRC bytes is RESI16 = 0x800D.
  static bool crc16_residue_ok(const std::vector<std::uint64_t>& payload,
                               std::uint64_t crc_lo, std::uint64_t crc_hi) {
    std::uint64_t res = crc16_update(crc16(payload), crc_lo & 0xFF);
    res = crc16_update(res, crc_hi & 0xFF);
    return res == 0x800D;
  }

  // ---- transmitter side: bytes -> line waveform (USB2.0 7.1.9 / 7.1.10) ----
  class Encoder {
   public:
    std::vector<LineBit> out;

    // Sync field 00000001: seven transitions then a hold. The hold opens the
    // stuff run at one, which is what the RTL's de-stuff register sees.
    void sync() {
      for (int i = 0; i < 7; ++i) {
        toggle();
      }
      hold();
      ones_ = 1;
    }

    // Raw data bits, LSB first, with the stuffing rule applied. Used both for
    // whole bytes and for the deliberately truncated packets of the harness.
    void raw_bits(std::uint64_t value, int nbits) {
      for (int i = 0; i < nbits; ++i) {
        const bool b = ((value >> i) & 1u) != 0;
        if (ones_ == 6) {
          toggle();  // stuff bit
          ones_ = 0;
        }
        if (b) {
          hold();
          ++ones_;
        } else {
          toggle();
          ones_ = 0;
        }
      }
    }

    void bytes(const std::vector<std::uint64_t>& bytes) {
      for (std::uint64_t byte : bytes) {
        raw_bits(byte, 8);
      }
    }

    // EOP: SE0 for two bit times, then the J that closes the packet.
    void eop() {
      out.push_back(line_se0());
      out.push_back(line_se0());
      out.push_back(line_j());
    }

   private:
    bool level_ = true;  // idle J
    int ones_ = 0;
    void hold() { out.push_back(LineBit{level_, false}); }
    void toggle() {
      level_ = !level_;
      out.push_back(LineBit{level_, false});
    }
  };

  static std::uint64_t pid_byte(std::uint64_t pid) {
    return (((~pid) & 0xF) << 4) | (pid & 0xF);
  }

  // Token: PID + 11-bit field (7-bit address, 4-bit endpoint) + CRC5.
  static std::vector<LineBit> token(std::uint64_t pid, std::uint64_t field11) {
    const std::uint64_t stream = (field11 & 0x7FF) | (crc5_bits(field11) << 11);
    Encoder e;
    e.sync();
    e.bytes({pid_byte(pid), stream & 0xFF, (stream >> 8) & 0xFF});
    e.eop();
    return e.out;
  }

  // Data packet: PID + payload + CRC16.
  static std::vector<LineBit> data_packet(std::uint64_t pid,
                                          const std::vector<std::uint64_t>& payload) {
    std::vector<std::uint64_t> all = {pid_byte(pid)};
    all.insert(all.end(), payload.begin(), payload.end());
    const std::vector<std::uint64_t> c = crc16_bytes(payload);
    all.insert(all.end(), c.begin(), c.end());
    Encoder e;
    e.sync();
    e.bytes(all);
    e.eop();
    return e.out;
  }

  // Data packet whose CRC16 field is corrupted (same length, bad residue).
  static std::vector<LineBit> data_packet_bad_crc(
      std::uint64_t pid, const std::vector<std::uint64_t>& payload) {
    std::vector<std::uint64_t> all = {pid_byte(pid)};
    all.insert(all.end(), payload.begin(), payload.end());
    const std::vector<std::uint64_t> c = crc16_bytes(payload);
    all.push_back((c[0] ^ 0xFFu) & 0xFF);
    all.push_back(c[1]);
    Encoder e;
    e.sync();
    e.bytes(all);
    e.eop();
    return e.out;
  }

  // Token whose CRC5 field is corrupted.
  static std::vector<LineBit> token_bad_crc(std::uint64_t pid, std::uint64_t field11) {
    const std::uint64_t stream =
        (field11 & 0x7FF) | (((crc5_bits(field11) ^ 0x1F) & 0x1F) << 11);
    Encoder e;
    e.sync();
    e.bytes({pid_byte(pid), stream & 0xFF, (stream >> 8) & 0xFF});
    e.eop();
    return e.out;
  }

  // Handshake: PID only.
  static std::vector<LineBit> handshake(std::uint64_t pid) {
    Encoder e;
    e.sync();
    e.bytes({pid_byte(pid)});
    e.eop();
    return e.out;
  }

  // ---- receiver side: line waveform -> the RTL's observable events ----
  // Mirrors the frozen receive path (usb_clk_recovery strobes, nrzi_decode,
  // usb_bit_destuff, usb_sync_detect, usb_recv_sm, usb_crc5/usb_crc16) but on
  // bit periods instead of clk_48 cycles: the harness drives one bit per
  // Params::kBitSamples cycles, so the strobe samples exactly one line bit.
  static Expected decode(const std::vector<LineBit>& wave) {
    Expected out;
    enum { kIdle = 0, kPid = 1, kDone = 2, kData = 3 };
    int state = kIdle;
    std::uint8_t destuff = 0;   // usb_bit_destuff.data (7 bits, no per-packet reset)
    // nrzi_decode.prev_i has no reset in the RTL: during the power-on reset the
    // strobe is continuously high, so by the time rst_n is released prev_i
    // already holds the idle J level.
    bool prev_j = true;
    std::uint8_t sync_reg = 0;  // usb_sync_detect.data
    std::uint8_t shift = 0;     // usb_recv_sm.shift_reg (start marker travels up)
    bool clear = false;         // usb_recv_sm.clear_shift
    std::uint8_t pid = 0;
    std::uint8_t crc5 = 0x1F;
    std::uint16_t crc16 = 0xFFFF;

    for (const LineBit& b : wave) {
      const bool j = b.j;
      const bool se0 = b.se0;
      const bool d = (j == prev_j);  // NRZI: same level means a one
      // The de-stuff strobe is suppressed when the last six bits were ones.
      const bool suppressed = (destuff == 0x3F);
      destuff = static_cast<std::uint8_t>(((destuff << 1) | (d ? 1 : 0)) & 0x7F);

      const bool sync = (sync_reg == 0x2A) && !j && !se0;
      sync_reg = static_cast<std::uint8_t>(((sync_reg << 1) | ((j || se0) ? 1 : 0)) & 0x7F);

      // CRC next states, evaluated from the pre-edge registers and this bit.
      const std::uint8_t crc5_n = crc5_step(crc5, d);
      const std::uint16_t crc16_n = crc16_step(crc16, d);
      const bool crc5_v = (crc5_n == 0x0C);
      const bool crc16_v = (crc16_n == 0x800D);

      if (state != kData) {  // CRC held in reset unless xpacket
        crc5 = 0x1F;
        crc16 = 0xFFFF;
      } else if (!suppressed) {
        crc5 = crc5_n;
        crc16 = crc16_n;
      }

      if (!suppressed) {
        const std::uint16_t next_shift =
            clear ? static_cast<std::uint16_t>(0x02 | (d ? 1 : 0))
                  : static_cast<std::uint16_t>(((shift << 1) | (d ? 1 : 0)) & 0x1FF);
        const bool full = (next_shift & 0x100) != 0;
        bool new_clear = false;
        switch (state) {
          case kIdle:
            if (sync) {
              state = kPid;
              new_clear = true;
            }
            break;
          case kPid:
            if (se0) {
              state = kIdle;
            } else if (full) {
              const std::uint8_t b8 = static_cast<std::uint8_t>(next_shift & 0xFF);
              if (((b8 >> 4) & 0xF) == ((~b8) & 0xF)) {
                new_clear = true;
                pid = static_cast<std::uint8_t>(reverse_bits((b8 >> 4) & 0xF, 4));
                state = kData;
                ++out.packets;
              } else {
                state = kDone;  // bad complement: ignore until the next SE0
              }
            }
            break;
          case kData:
            if (se0) {
              state = kIdle;
            } else if (full) {
              new_clear = true;
              out.bytes.push_back(ByteObs{pid,
                                          static_cast<std::uint8_t>(
                                              reverse_bits(next_shift & 0xFF, 8)),
                                          crc5_v, crc16_v});
            }
            break;
          default:  // kDone
            if (se0) {
              state = kIdle;
            }
            break;
        }
        shift = static_cast<std::uint8_t>(next_shift & 0xFF);
        clear = new_clear;
      }
      prev_j = j;
    }
    return out;
  }

  // Self-check of the oracle: every encoded packet must decode to its own PID,
  // bytes and CRC verdict, and the two CRC formulations must agree.
  static bool self_check() {
    // CRC5: LFSR and polynomial long division must agree, and a transmitted
    // CRC5 must leave the receiver residue at 0x0C.
    for (std::uint64_t field = 0; field < 0x800; field += 37) {
      if (crc5_lfsr(field) != crc5_long_division(field)) {
        return false;
      }
      if (!crc5_residue_ok(field | (crc5_bits(field) << 11))) {
        return false;
      }
    }
    // CRC16: a transmitted CRC16 must leave the receiver residue at 0x800D,
    // and a corrupted one must not.
    const std::vector<std::vector<std::uint64_t>> payloads = {
        {}, {0x00u}, {0xFFu, 0xFFu}, {0x11u, 0x22u, 0x33u, 0x44u}, {0x80u, 0x01u}};
    for (const auto& p : payloads) {
      const std::vector<std::uint64_t> c = crc16_bytes(p);
      if (!crc16_residue_ok(p, c[0], c[1])) {
        return false;
      }
      if (crc16_residue_ok(p, (c[0] ^ 0xFFu) & 0xFF, c[1])) {
        return false;
      }
    }
    // Round trip: encode a token, a data packet and a handshake, then decode
    // the waveform with the idle J in front of each packet.
    std::vector<LineBit> wave(4, line_j());
    const std::vector<std::vector<LineBit>> packets = {
        token(0x9, 0x105),                                  // IN addr 5 ep 2
        data_packet(0x3, {0x11u, 0x22u, 0x33u, 0x44u}),     // DATA0
        handshake(0x2),                                     // ACK
        token_bad_crc(0x5, 0x02A),                          // SOF, bad CRC5
        data_packet_bad_crc(0xB, {0x55u, 0xAAu}),           // DATA1, bad CRC16
    };
    for (const auto& p : packets) {
      wave.insert(wave.end(), p.begin(), p.end());
      wave.insert(wave.end(), 12, line_j());
    }
    const Expected e = decode(wave);
    // 2 token bytes, 4 payload + 2 CRC16 bytes, no handshake byte, 2 bytes for
    // the corrupted token and 2 payload + 2 CRC16 for the corrupted data packet.
    if (e.packets != 5 || e.bytes.size() != 14) {
      return false;
    }
    if (e.bytes[0].pid != 0x9 || e.bytes[2].pid != 0x3 || e.bytes[8].pid != 0x5 ||
        e.bytes[10].pid != 0xB) {
      return false;
    }
    if (e.bytes[0].value != 0x05) {
      return false;  // token byte 0 = the field's low byte (address 5)
    }
    if (!e.bytes[1].crc5_ok || e.bytes[1].crc16_ok) {
      return false;  // token byte 1 completes the CRC5 residue
    }
    if (e.bytes[9].crc5_ok || e.bytes[2].crc16_ok) {
      return false;  // corrupted token CRC5 / mid-packet CRC16 never "ok"
    }
    if (e.bytes[2].value != 0x11 || e.bytes[5].value != 0x44) {
      return false;  // DATA0 payload bytes
    }
    if (e.bytes[6].crc16_ok || !e.bytes[7].crc16_ok) {
      return false;  // the CRC16 residue only checks out on the last byte
    }
    if (e.bytes[13].crc16_ok) {
      return false;  // corrupted CRC16 must not pass the residue test
    }
    return true;
  }

 private:
  static std::uint8_t crc5_step(std::uint8_t crc, bool d) {
    const bool top = ((crc >> 4) & 1u) != 0;
    std::uint8_t next = static_cast<std::uint8_t>((crc << 1) & 0x1E);
    if (top != d) {
      next ^= 0x05;
    }
    return next;
  }

  static std::uint16_t crc16_step(std::uint16_t crc, bool d) {
    const bool top = ((crc >> 15) & 1u) != 0;
    std::uint16_t next = static_cast<std::uint16_t>((crc << 1) & 0xFFFE);
    if (top != d) {
      next ^= 0x8005;
    }
    return next;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
class UsbRecvArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<std::vector<LineBit>> line{"line"};
  sc_core::sc_fifo_out<Expected> events{"events"};

  SC_HAS_PROCESS(UsbRecvArch);
  explicit UsbRecvArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const std::vector<LineBit> wave = line.read();
      // One bit period per line bit.
      wait(wave.size() * Params::kBitSamples * sc_core::sc_time(10, sc_core::SC_NS));
      events.write(UsbRecvContractView::decode(wave));
    }
  }
};

}  // namespace usb2p0_core_dual_core_0035
}  // namespace cbb_sc
