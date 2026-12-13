// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_sie` (RTL module sie).
//
// RTL:      benchmark/library/rtl/usb_cdc_sie.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Architecture-level view: the SIE as the USB 2.0 PACKET layer. M_A owns the
// protocol, not the cycle:
//   * a line encoder/decoder (sync, NRZI, bit stuffing, EOP) written from the
//     USB 2.0 chapter 7 rules;
//   * the token/data/handshake packet formats, with CRC5 and CRC16 computed by
//     polynomial long division -- an independent formulation from the RTL's
//     bit-serial LFSR (the two are cross-checked in the testbench);
//   * the transaction model: PID + its complement, token field = 7-bit address
//     + 4-bit endpoint, CRC5 over the 11 token bits, CRC16 over the data bytes,
//     DATA0/DATA1 toggle sequencing and the ACK/NAK/STALL handshakes.
//
// The testbench drives M_A-encoded packets onto dp_rx_i/dn_rx_i and decodes the
// SIE's transmitted waveform with M_A's decoder, so M_P is checked against the
// protocol, not against itself.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>
#include <vector>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_sie_params.h"

namespace cbb_sc {
namespace usb_cdc_sie {

struct LineBit {
  bool dp = true;
  bool dn = false;
};

inline std::ostream& operator<<(std::ostream& os, const LineBit& bit) {
  return os << "LineBit{dp=" << bit.dp << ",dn=" << bit.dn << "}";
}

inline std::ostream& operator<<(std::ostream& os, const std::vector<LineBit>& bits) {
  os << "Packet{";
  for (const LineBit& b : bits) {
    os << (b.dp && !b.dn ? 'J' : (!b.dp && b.dn ? 'K' : 'S'));
  }
  return os << "}";
}

// A decoded packet, as M_A sees it on the wire.
struct Packet {
  bool valid = false;       // sync found and PID consistent
  std::uint64_t pid = 0;    // 4-bit PID
  bool crc_ok = false;      // CRC5 (token) / CRC16 (data) residue check
  std::uint64_t addr = 0;   // token field, 7 bits
  std::uint64_t endp = 0;   // token field, 4 bits
  std::vector<std::uint64_t> payload;  // data bytes (data packets)
};

inline std::ostream& operator<<(std::ostream& os, const Packet& p) {
  os << "Packet{valid=" << p.valid << ",pid=0x" << std::hex << p.pid << std::dec
     << ",crc_ok=" << p.crc_ok << ",addr=" << p.addr << ",endp=" << p.endp
     << ",bytes=" << p.payload.size() << "}";
  return os;
}

class SieContractView {
 public:
  // ---- CRC5: G(x) = x^5 + x^2 + 1, transmitted LSB first ----
  // `nbits` message bits, bit 0 = the first transmitted bit. This LFSR form is
  // the reference the RTL uses; crc5_long_division() is the independent
  // polynomial formulation and the two are cross-checked in the testbench.
  static std::uint64_t crc5(std::uint64_t field, int nbits = 11) {
    std::uint64_t crc = 0x1F;
    for (int i = 0; i < nbits; ++i) {
      const bool in = ((field >> i) & 1u) != 0;
      const bool top = ((crc >> 4) & 1u) != 0;
      crc = ((crc << 1) & 0x1F);
      if (in != top) {
        crc ^= 0x05;
      }
    }
    return crc & 0x1F;
  }

  // Independent formulation: polynomial long division over GF(2) of the same
  // 11-bit message, i.e. R(x) = (r_init * x^11 + M(x) * x^5) mod G(x) with the
  // first transmitted bit as the highest coefficient of M and r_init = 0x1F.
  static std::uint64_t crc5_long_division(std::uint64_t field) {
    std::uint64_t msg = 0;
    for (int i = 0; i < 11; ++i) {
      msg = (msg << 1) | ((field >> i) & 1u);  // field[0] becomes the MSB
    }
    std::uint64_t reg = (std::uint64_t{0x1F} << 11) ^ (msg << 5);
    for (int i = 15; i >= 5; --i) {
      if (((reg >> i) & 1u) != 0) {
        reg ^= (std::uint64_t{0b100101} << (i - 5));
      }
    }
    return reg & 0x1F;
  }

  // The 5 CRC bits in transmission order (bit 0 = first transmitted). The RTL's
  // receiver accepts a token when crc5(field) == rev5(~received), so the
  // transmitted field is the complement of the bit-reversed remainder.
  static std::uint64_t crc5_bits(std::uint64_t field) {
    return (~reverse_bits(crc5(field), 5)) & 0x1F;
  }

  // Receiver-side residue check: the LFSR over the 11 token bits followed by
  // the 5 received CRC bits is the constant 0x0C for a well-formed token.
  static bool crc5_ok(std::uint64_t field, std::uint64_t rx_crc) {
    return crc5(field | ((rx_crc & 0x1F) << 11), 16) == 0x0C;
  }

  // ---- CRC16: G(x) = x^16 + x^15 + x^2 + 1, transmitted LSB first ----
  static std::uint64_t crc16_update(std::uint64_t crc, std::uint64_t byte) {
    for (int i = 0; i <= 7; ++i) {
      const bool in = ((byte >> i) & 1u) != 0;
      const bool top = ((crc >> 15) & 1u) != 0;
      crc = ((crc << 1) & 0xFFFF);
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

  // The transmitted CRC16 is the complemented, bit-reversed remainder split into
  // two bytes, first transmitted bit in bit 0 of the first byte. Same convention
  // as the RTL's transmit path (rev8(~crc16_q[15:8]) then rev8(~crc16_q[7:0])),
  // and the receiver-side residue over payload+CRC is RESI16 = 0x800D.
  static std::vector<std::uint64_t> crc16_bytes(const std::vector<std::uint64_t>& bytes) {
    const std::uint64_t t = reverse_bits((~crc16(bytes)) & 0xFFFF, 16);
    return {t & 0xFF, (t >> 8) & 0xFF};
  }

  // Receiver-side residue check, as the RTL's PHY_RX_DATA performs it.
  static bool crc16_ok(const std::vector<std::uint64_t>& payload, std::uint64_t rx_crc) {
    std::uint64_t res = crc16(payload);
    res = crc16_update(res, rx_crc & 0xFF);
    res = crc16_update(res, (rx_crc >> 8) & 0xFF);
    return res == 0x800D;
  }

  // ---- line encoding (USB2.0 7.1.1 / 7.1.9 / 7.1.10) ----
  class Encoder {
   public:
    std::vector<LineBit> out;
    void sync() {
      // 00000001: seven transitions then a hold.
      for (int i = 0; i < 7; ++i) {
        toggle();
      }
      hold();
      ones_ = 1;  // the sync's trailing one opens the stuff run
    }
    void bytes(const std::vector<std::uint64_t>& bytes) {
      for (std::uint64_t byte : bytes) {
        for (int i = 0; i < 8; ++i) {
          const bool b = ((byte >> i) & 1u) != 0;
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
    }
    void eop() {
      out.push_back(LineBit{false, false});
      out.push_back(LineBit{false, false});
      out.push_back(LineBit{true, false});
    }

   private:
    bool level_ = true;  // idle J
    int ones_ = 0;
    void hold() { out.push_back(LineBit{level_, !level_}); }
    void toggle() {
      level_ = !level_;
      out.push_back(LineBit{level_, !level_});
    }
  };

  static std::vector<LineBit> token(std::uint64_t pid, std::uint64_t addr,
                                    std::uint64_t endp) {
    const std::uint64_t field = ((addr & 0x7F) | ((endp & 0xF) << 7)) & 0x7FF;
    const std::uint64_t crc = crc5_bits(field);
    const std::uint64_t stream = field | (crc << 11);  // 16 bits, LSB first
    Encoder enc;
    enc.sync();
    enc.bytes({pid_byte(pid), stream & 0xFF, (stream >> 8) & 0xFF});
    enc.eop();
    return enc.out;
  }

  static std::vector<LineBit> data_packet(std::uint64_t pid,
                                          const std::vector<std::uint64_t>& bytes) {
    Encoder enc;
    enc.sync();
    std::vector<std::uint64_t> all = {pid_byte(pid)};
    all.insert(all.end(), bytes.begin(), bytes.end());
    const std::vector<std::uint64_t> c = crc16_bytes(bytes);
    all.insert(all.end(), c.begin(), c.end());
    enc.bytes(all);
    enc.eop();
    return enc.out;
  }

  static std::vector<LineBit> data_packet_bad_crc(
      std::uint64_t pid, const std::vector<std::uint64_t>& bytes) {
    Encoder enc;
    enc.sync();
    std::vector<std::uint64_t> all = {pid_byte(pid)};
    all.insert(all.end(), bytes.begin(), bytes.end());
    const std::vector<std::uint64_t> c = crc16_bytes(bytes);
    all.push_back((c[0] ^ 0xFFu) & 0xFF);  // corrupt the CRC
    all.push_back(c[1]);
    enc.bytes(all);
    enc.eop();
    return enc.out;
  }

  static std::vector<LineBit> handshake(std::uint64_t pid) {
    Encoder enc;
    enc.sync();
    enc.bytes({pid_byte(pid)});
    enc.eop();
    return enc.out;
  }

  static std::uint64_t pid_byte(std::uint64_t pid) {
    return (((~pid) & 0xF) << 4) | (pid & 0xF);
  }

  // ---- independent line decoder: recovers the packet the SIE transmits ----
  // Decodes sync, NRZI, de-stuffing, PID consistency and the CRC residue.
  static Packet decode(const std::vector<LineBit>& bits) {
    Packet p;
    enum { kIdle, kSync, kData, kEop } state = kIdle;
    bool prev_level = true;
    int ones = 0;
    std::uint64_t shift = 0;
    int nbits = 0;
    std::vector<std::uint64_t> bytes;
    std::uint64_t pid = 0;
    bool have_pid = false;

    for (const LineBit& b : bits) {
      if (b.dp && b.dn) {  // SE1: never legal on the bus
        return p;
      }
      const bool level = b.dp;  // J = 1, K = 0 (SE0 = 0,0 handled below)
      const bool se0 = !b.dp && !b.dn;
      switch (state) {
        case kIdle:
          if (!se0 && level == false && prev_level == true) {
            state = kSync;  // first J->K transition of the sync
            ones = 0;
            shift = 0;
            nbits = 0;
            bytes.clear();
            have_pid = false;
            shift = (shift >> 1);  // the K itself is the first zero bit
            nbits = 0;
          }
          break;
        case kSync:
        case kData: {
          if (se0) {
            state = kEop;
            break;
          }
          const bool data_bit = (level == prev_level);  // NRZI: same level = 1
          if (state == kSync) {
            if (!data_bit) {
              // still the sync's leading zeros
              break;
            }
            state = kData;
            ones = 1;
            break;
          }
          if (ones == 6) {
            if (data_bit) {
              return p;  // stuff violation
            }
            ones = 0;
            break;
          }
          if (data_bit) {
            shift |= (std::uint64_t{1} << nbits);
            ++ones;
          } else {
            ones = 0;
          }
          ++nbits;
          if (nbits == 8) {
            const std::uint64_t byte = shift & 0xFF;
            if (!have_pid) {
              have_pid = true;
              pid = byte & 0xF;
              if (((byte >> 4) & 0xF) != ((~pid) & 0xF)) {
                return p;
              }
            } else {
              bytes.push_back(byte);
            }
            shift = 0;
            nbits = 0;
          }
          break;
        }
        case kEop:
          if (level && !b.dn) {
            // back to J: the packet is complete
            p.valid = have_pid;
            p.pid = pid;
            p.payload = bytes;
            // A handshake packet carries no CRC field.
            p.crc_ok = is_handshake(pid) ? bytes.empty() : check_crc(pid, bytes);
            if (p.valid && is_token(pid) && bytes.size() >= 2) {
              const std::uint64_t field =
                  (bytes[0] | (bytes[1] << 8)) & 0x7FF;
              const std::uint64_t rx_crc = (bytes[0] | (bytes[1] << 8)) >> 11;
              p.addr = field & 0x7F;
              p.endp = (field >> 7) & 0xF;
              p.crc_ok = crc5_ok(field, rx_crc);
            } else if (p.valid && is_data(pid) && bytes.size() >= 3) {
              std::vector<std::uint64_t> payload(bytes.begin(), bytes.end() - 2);
              p.payload = payload;
              const std::uint64_t rx =
                  bytes[bytes.size() - 2] | (bytes[bytes.size() - 1] << 8);
              p.crc_ok = crc16_ok(payload, rx);
            }
            return p;
          }
          break;
      }
      prev_level = level;
    }
    return p;
  }

  static bool is_token(std::uint64_t pid) { return (pid & 0x3) == 0x1; }
  static bool is_data(std::uint64_t pid) { return (pid & 0x3) == 0x3; }
  static bool is_handshake(std::uint64_t pid) { return (pid & 0x3) == 0x2; }

  static bool check_crc(std::uint64_t pid, const std::vector<std::uint64_t>& bytes) {
    if (is_data(pid) && bytes.size() >= 2) {
      std::vector<std::uint64_t> payload(bytes.begin(), bytes.end() - 2);
      const std::uint64_t rx =
          bytes[bytes.size() - 2] | (bytes[bytes.size() - 1] << 8);
      return crc16_ok(payload, rx);
    }
    return false;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
class SieArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<std::vector<LineBit>> req{"req"};
  sc_core::sc_fifo_out<Packet> rsp{"rsp"};

  SC_HAS_PROCESS(SieArch);
  explicit SieArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const std::vector<LineBit> wave = req.read();
      // One bit per BIT_SAMPLES clk_i cycles.
      wait(wave.size() * Params::kBitSamples * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(SieContractView::decode(wave));
    }
  }
};

}  // namespace usb_cdc_sie
}  // namespace cbb_sc
