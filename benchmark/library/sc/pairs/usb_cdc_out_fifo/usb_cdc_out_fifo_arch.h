// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
//
// M_A companion for frozen library module `usb_cdc_out_fifo` (RTL module out_fifo).
//
// RTL:      benchmark/library/rtl/usb_cdc_out_fifo.v
// Contract: benchmark/library/contracts/usb_cdc_0002.json
//
// Architecture-level view: the OUT FIFO as two byte queues over one capacity,
//
//   * `q`  EOP-confirmed bytes, the ones the application may read
//   * `w`  bytes written by the SIE but not yet confirmed by an EOP
//
// `out_full_o` is high when q+w reach the capacity, `out_empty_o` when `q` is
// empty and nothing is staged in the app-side pipeline register, and
// `out_nak_o` latches when the SIE presents a byte while the FIFO is full. An
// EOP (out_ready_i with out_valid_i low) either commits `w` into `q` or, if a
// NAK was latched, rolls the write pointer back and discards it.
#pragma once

#include <systemc>

#include <cstdint>
#include <deque>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "usb_cdc_out_fifo_params.h"

namespace cbb_sc {
namespace usb_cdc_out_fifo {

struct OutFifoOut {
  std::uint64_t data = 0;
  bool valid = false;
  bool full = false;
  bool empty = true;
  bool nak = false;
};

inline std::ostream& operator<<(std::ostream& os, const OutFifoOut& o) {
  return os << "OutFifoOut{data=0x" << std::hex << o.data << std::dec
            << ",valid=" << o.valid << ",full=" << o.full << ",empty=" << o.empty
            << ",nak=" << o.nak << "}";
}

class OutFifoContractView {
 public:
  void reset() {
    q_.clear();
    w_.clear();
    nak_q_ = false;
    adq_ = 0;
    avq_ = false;
    avqq_ = false;
  }

  OutFifoOut step(bool rst_n, bool gate, bool out_valid, std::uint64_t out_data,
                  bool out_err, bool out_ready, bool app_ready) {
    if (!rst_n) {
      reset();
      return outputs();
    }
    const bool full_pre =
        (q_.size() + w_.size()) == static_cast<std::size_t>(Params::kOutLength - 1);

    std::deque<std::uint64_t> q = q_;
    std::deque<std::uint64_t> w = w_;
    bool n_nak = nak_q_;
    if (gate && out_ready) {
      if (out_err) {  // abort the packet reception
        w.clear();
        n_nak = false;
      } else if (!out_valid) {  // EOP
        if (nak_q_) {
          w.clear();
        } else {
          q.insert(q.end(), w.begin(), w.end());
          w.clear();
        }
        n_nak = false;
      } else if (full_pre || nak_q_) {
        n_nak = true;
      } else {
        w.push_back(out_data & Params::kDataMask);
        n_nak = false;
      }
    }

    bool n_avq = avq_;
    bool n_avqq = avqq_;
    std::uint64_t n_adq = adq_;
    if (app_ready && avq_) {
      n_avq = false;
    }
    if (gate) {
      n_avqq = avq_;
      if (!q_.empty()) {  // out_empty from the PRE-edge confirmed pointers
        if (!avq_ || (app_ready && avq_)) {
          n_adq = q_.front();
          n_avq = true;
          n_avqq = true;
          q.pop_front();
        }
      }
    }

    q_ = q;
    w_ = w;
    nak_q_ = n_nak;
    adq_ = n_adq;
    avq_ = n_avq;
    avqq_ = n_avqq;
    return outputs();
  }

  OutFifoOut outputs() const {
    OutFifoOut o;
    o.data = adq_;
    o.valid = avq_;
    o.full = (q_.size() + w_.size()) == static_cast<std::size_t>(Params::kOutLength - 1);
    o.empty = q_.empty() && !avqq_;
    o.nak = nak_q_;
    return o;
  }

  // --- independent-oracle accessors used by the testbench ---
  bool confirmed_empty() const { return q_.empty(); }
  std::uint64_t confirmed_front() const { return q_.empty() ? 0 : q_.front(); }
  std::size_t occupancy() const { return q_.size() + w_.size(); }
  bool is_full() const {
    return (q_.size() + w_.size()) == static_cast<std::size_t>(Params::kOutLength - 1);
  }

 private:
  std::deque<std::uint64_t> q_;
  std::deque<std::uint64_t> w_;
  bool nak_q_ = false;
  std::uint64_t adq_ = 0;
  bool avq_ = false;
  bool avqq_ = false;
};

// SC wrapper: transactional boundary for architecture composition checks.
class OutFifoArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<std::uint64_t> bytes{"bytes"};
  sc_core::sc_fifo_out<std::uint64_t> drained{"drained"};

  SC_HAS_PROCESS(OutFifoArch);
  explicit OutFifoArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    while (true) {
      const std::uint64_t byte = bytes.read();
      wait(sc_core::sc_time(40, sc_core::SC_NS));  // one clk_gate_i period
      drained.write(byte);
    }
  }
};

}  // namespace usb_cdc_out_fifo
}  // namespace cbb_sc
