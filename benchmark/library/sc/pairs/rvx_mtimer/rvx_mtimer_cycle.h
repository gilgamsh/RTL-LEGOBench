// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `rvx_mtimer` (RTL module
// rvx_mtimer).
//
// RTL:      benchmark/library/rtl/rvx_mtimer.sv
// Contract: none (the RTL is the contract).
//
// Cycle-accurate companion. One `eval` per posedge, mirroring the RTL's always
// blocks:
//
//   Tn.pre  : inputs and register values sampled at the posedge
//   Tn.edge : cr_en/mtime/mtimecmp/irq and the bus registers are written from
//             pre-edge values; mtime advances only when cr_en is set and no
//             half-word write is in progress
//   Tn.post : read_data/read_response/write_response/irq are driven from the
//             post-edge registers
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "rvx_mtimer_params.h"

namespace cbb_sc {
namespace rvx_mtimer {

template <typename P = Params>
class RvxMtimerCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clock{"clock"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<std::uint64_t> rw_address{"rw_address"};
  sc_core::sc_in<bool> read_request{"read_request"};
  sc_core::sc_in<std::uint64_t> write_data{"write_data"};
  sc_core::sc_in<std::uint64_t> write_strobe{"write_strobe"};
  sc_core::sc_in<bool> write_request{"write_request"};
  sc_core::sc_out<std::uint64_t> read_data{"read_data"};
  sc_core::sc_out<bool> read_response{"read_response"};
  sc_core::sc_out<bool> write_response{"write_response"};
  sc_core::sc_out<bool> irq{"irq"};

  SC_HAS_PROCESS(RvxMtimerCycle);
  explicit RvxMtimerCycle(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clock.pos();
  }

 private:
  void reset_all() {
    cr_en_ = false;
    mtime_ = 0;
    mtimecmp_ = P::kMtimecmpReset;
    read_data_ = 0;
    read_response_ = false;
    write_response_ = false;
    irq_ = false;
  }

  void eval() {
    if (reset.read()) {
      reset_all();
      drive_outputs();
      return;
    }
    const bool cr_pre = cr_en_;
    const std::uint64_t mtime_pre = mtime_;
    const std::uint64_t mtimecmp_pre = mtimecmp_;
    const std::uint64_t mtime_plus_1 = mtime_pre + 1;

    const std::uint64_t address = rw_address.read() & mask_of(P::kAddressWidth);
    const std::uint64_t reg = P::reg_address(address);
    const bool aligned = P::aligned(address);
    const bool write = write_request.read() && aligned &&
                       P::word_strobe(write_strobe.read());
    const std::uint64_t data = write_data.read() & P::kDataMask;

    // always @(*): the write decode. Only an mtime half-word write suppresses
    // the counter; a CR or mtimecmp write leaves it running.
    const bool mtime_l_update = write && reg == P::kRegMtimeL;
    const bool mtime_h_update = write && reg == P::kRegMtimeH;
    const bool mtimecmp_l_update = write && reg == P::kRegMtimecmpL;
    const bool mtimecmp_h_update = write && reg == P::kRegMtimecmpH;
    if (write && reg == P::kRegCr) {
      cr_en_ = (data & 1u) != 0;
    }
    if (mtime_l_update) {
      mtime_ = data | (mtime_plus_1 & ~mask_of(32));
    } else if (mtime_h_update) {
      mtime_ = (mtime_plus_1 & mask_of(32)) | (data << 32);
    } else if (cr_pre) {
      mtime_ = mtime_plus_1;
    }
    if (mtimecmp_l_update) {
      mtimecmp_ = (mtimecmp_pre & ~mask_of(32)) | data;
    }
    if (mtimecmp_h_update) {
      mtimecmp_ = (mtimecmp_pre & mask_of(32)) | (data << 32);
    }

    if (read_request.read() && aligned) {
      switch (reg) {
        case P::kRegCr: read_data_ = cr_pre ? 1u : 0u; break;
        case P::kRegMtimeL: read_data_ = mtime_pre & mask_of(32); break;
        case P::kRegMtimeH: read_data_ = (mtime_pre >> 32) & mask_of(32); break;
        case P::kRegMtimecmpL: read_data_ = mtimecmp_pre & mask_of(32); break;
        case P::kRegMtimecmpH: read_data_ = (mtimecmp_pre >> 32) & mask_of(32); break;
        default: break;  // unmapped: hold
      }
    }

    // The IRQ register is only re-evaluated on cycles without a timer-register
    // update (a CR write does not hold it).
    if (!(mtime_l_update || mtime_h_update || mtimecmp_l_update ||
          mtimecmp_h_update)) {
      irq_ = mtime_pre >= mtimecmp_pre;
    }

    read_response_ = read_request.read();
    write_response_ = write_request.read();
    drive_outputs();
  }

  void drive_outputs() {
    read_data.write(read_data_);
    read_response.write(read_response_);
    write_response.write(write_response_);
    irq.write(irq_);
  }

  bool cr_en_ = false;
  std::uint64_t mtime_ = 0;
  std::uint64_t mtimecmp_ = P::kMtimecmpReset;
  std::uint64_t read_data_ = 0;
  bool read_response_ = false;
  bool write_response_ = false;
  bool irq_ = false;
};

}  // namespace rvx_mtimer
}  // namespace cbb_sc
