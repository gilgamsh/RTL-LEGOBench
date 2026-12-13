// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `rvx_mtimer` (RTL module
// rvx_mtimer).
//
// RTL:      benchmark/library/rtl/rvx_mtimer.sv
// Contract: none (the RTL is the contract).
//
// Architecture-level companion: the contract view of a machine timer is a
// 64-bit up-counter enabled by CR, a 64-bit comparator with independently
// writable halves, and a level interrupt that is registered from
// `mtime >= mtimecmp`.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "rvx_mtimer_params.h"

namespace cbb_sc {
namespace rvx_mtimer {

struct MtimerRequest {
  bool reset = false;
  std::uint64_t address = 0;
  bool read_request = false;
  std::uint64_t write_data = 0;
  std::uint64_t write_strobe = 0;
  bool write_request = false;
};

struct MtimerResponse {
  std::uint64_t read_data = 0;
  bool read_response = false;
  bool write_response = false;
  bool irq = false;
};

inline std::ostream& operator<<(std::ostream& os, const MtimerRequest& request) {
  return os << "MtimerRequest{addr=" << request.address
            << ",rd=" << request.read_request << ",wr=" << request.write_request
            << "}";
}

inline std::ostream& operator<<(std::ostream& os, const MtimerResponse& response) {
  return os << "MtimerResponse{read_data=0x" << std::hex << response.read_data
            << std::dec << ",irq=" << response.irq << "}";
}

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct MtimerContractView {
  struct StepView {
    bool cr_en = false;
    std::uint64_t mtime = 0;
    std::uint64_t mtimecmp = P::kMtimecmpReset;
    std::uint64_t read_data = 0;
    bool read_response = false;
    bool write_response = false;
    bool irq = false;

    void reset() {
      cr_en = false;
      mtime = 0;
      mtimecmp = P::kMtimecmpReset;
      read_data = 0;
      read_response = false;
      write_response = false;
      irq = false;
    }

    MtimerResponse step(const MtimerRequest& request) {
      if (request.reset) {
        reset();
        return snapshot();
      }
      // Every register update and every read uses the pre-edge values.
      const bool cr_pre = cr_en;
      const std::uint64_t mtime_pre = mtime;
      const std::uint64_t mtimecmp_pre = mtimecmp;

      const std::uint64_t address = request.address & mask_of(P::kAddressWidth);
      const std::uint64_t reg = P::reg_address(address);
      const bool aligned = P::aligned(address);
      const bool write = request.write_request && aligned &&
                         P::word_strobe(request.write_strobe);
      const std::uint64_t data = request.write_data & P::kDataMask;
      const std::uint64_t mtime_next = mtime_pre + 1;

      // Write decode. Only a half-word write of mtime suppresses the counter;
      // a CR or mtimecmp write leaves the counter running.
      const bool mtime_l_update = write && reg == P::kRegMtimeL;
      const bool mtime_h_update = write && reg == P::kRegMtimeH;
      const bool mtimecmp_l_update = write && reg == P::kRegMtimecmpL;
      const bool mtimecmp_h_update = write && reg == P::kRegMtimecmpH;
      if (write && reg == P::kRegCr) {
        cr_en = (data & 1u) != 0;
      }
      if (mtime_l_update) {
        mtime = data | (mtime_next & ~mask_of(32));
      } else if (mtime_h_update) {
        mtime = (mtime_next & mask_of(32)) | (data << 32);
      } else if (cr_pre) {
        mtime = mtime_next;
      }
      if (mtimecmp_l_update) {
        mtimecmp = (mtimecmp_pre & ~mask_of(32)) | data;
      }
      if (mtimecmp_h_update) {
        mtimecmp = (mtimecmp_pre & mask_of(32)) | (data << 32);
      }

      // Read decode, from the pre-edge registers.
      if (request.read_request && aligned) {
        switch (reg) {
          case P::kRegCr: read_data = cr_pre ? 1u : 0u; break;
          case P::kRegMtimeL: read_data = mtime_pre & mask_of(32); break;
          case P::kRegMtimeH: read_data = (mtime_pre >> 32) & mask_of(32); break;
          case P::kRegMtimecmpL: read_data = mtimecmp_pre & mask_of(32); break;
          case P::kRegMtimecmpH: read_data = (mtimecmp_pre >> 32) & mask_of(32); break;
          default: break;  // unmapped: hold
        }
      }

      // irq is only re-evaluated on cycles without a timer-register update (a
      // CR write does not hold it).
      if (!(mtime_l_update || mtime_h_update || mtimecmp_l_update ||
            mtimecmp_h_update)) {
        irq = mtime_pre >= mtimecmp_pre;
      }
      read_response = request.read_request;
      write_response = request.write_request;
      return snapshot();
    }

    MtimerResponse snapshot() const {
      MtimerResponse rsp;
      rsp.read_data = read_data;
      rsp.read_response = read_response;
      rsp.write_response = write_response;
      rsp.irq = irq;
      return rsp;
    }
  };
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class RvxMtimerArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<MtimerRequest> req{"req"};
  sc_core::sc_fifo_out<MtimerResponse> rsp{"rsp"};

  static constexpr int kResponseLatency = 1;

  SC_HAS_PROCESS(RvxMtimerArch);
  explicit RvxMtimerArch(sc_core::sc_module_name name) : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    typename MtimerContractView<P>::StepView view;
    while (true) {
      const MtimerRequest request = req.read();
      const MtimerResponse response = view.step(request);
      wait(kResponseLatency * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(response);
    }
  }
};

}  // namespace rvx_mtimer
}  // namespace cbb_sc
