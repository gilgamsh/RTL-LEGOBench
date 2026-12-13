// SPDX-License-Identifier: MIT
//
// M_A companion for frozen library module `helmholtz_resonator`.
//
// RTL:      benchmark/library/rtl/helmholtz_resonator.sv
// Contract: benchmark/library/contracts/helmholtz_0001.json
//
// Architecture-level companion: the contract view of this module is a four-state
// calibration FSM plus a second-order resonator, advanced one sample per
// transaction.  The registers live in `HelmholtzState` so the caller can hold
// state without a simulation kernel; M_P models the same state at port level.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "helmholtz_resonator_params.h"

namespace cbb_sc {
namespace helmholtz_resonator {

constexpr std::int64_t sign_extend(std::uint64_t value, int width) {
  const std::uint64_t sign = std::uint64_t{1} << (width - 1);
  return static_cast<std::int64_t>((value ^ sign) - sign);
}

constexpr std::int64_t wrap_signed(std::int64_t value, int width) {
  return sign_extend(static_cast<std::uint64_t>(value) & mask_of(width), width);
}

struct Request {
  bool rst = false;
  bool calibrate = false;
  std::uint64_t audio_in = 0;
  std::uint64_t target_freq = 0;
  std::uint64_t q_factor = 0;
};

struct Response {
  bool cal_done = false;
  std::uint64_t audio_out = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  return os << "Request{rst=" << rq.rst << ",calibrate=" << rq.calibrate
            << ",audio_in=" << sign_extend(rq.audio_in, Params::kWidth)
            << ",target_freq=" << rq.target_freq << ",q_factor=" << rq.q_factor << "}";
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  return os << "Response{cal_done=" << rsp.cal_done
            << ",audio_out=" << sign_extend(rsp.audio_out, Params::kWidth) << "}";
}

// Architectural state: exactly the RTL's registers.
struct HelmholtzState {
  int state = 0;  // 0 IDLE, 1 CALIBRATING, 2 DONE, 3 PROCESSING
  std::uint64_t calibration_factor = 128;
  std::uint64_t current_freq = 100;
  bool cal_done = false;
  std::int64_t x = 0;
  std::int64_t y = 0;
  std::int64_t fb = 0;
};

// Contract-level functional view, usable without a simulation kernel.
template <typename P = Params>
struct HelmholtzResonatorContractView {
  static Response step(HelmholtzState& st, const Request& rq) {
    const std::uint64_t target = rq.target_freq & mask_of(16);
    const std::uint64_t qf = rq.q_factor & mask_of(8);
    const std::int64_t audio = sign_extend(rq.audio_in, P::kWidth);
    const int prev_state = st.state;

    // ---- combinational block: frequency error and percentage
    const std::uint64_t freq_error = (target > st.current_freq)
                                         ? (target - st.current_freq)
                                         : (st.current_freq - target);
    std::uint64_t error_percent = 0;
    if (target != 0) {
      // RTL: (freq_error * 32'd100) / {16'b0, target_freq}, 32-bit unsigned.
      error_percent = static_cast<std::uint64_t>(
          ((freq_error * 100u) & 0xFFFFFFFFu) / target);
    }

    // ---- combinational block: next state
    int next_state = prev_state;
    switch (prev_state) {
      case 0:
        if (rq.calibrate) next_state = 1;
        break;
      case 1:
        if ((target == 0) || (error_percent < static_cast<std::uint64_t>(P::kCalTolerance)))
          next_state = 2;
        break;
      case 2:
        if (!rq.calibrate) next_state = 3;
        break;
      case 3:
        if (rq.calibrate) next_state = 1;
        break;
      default:
        break;
    }

    // ---- combinational block: resonator coefficients (pre-edge registers)
    const std::int64_t coeff_a = sign_extend(st.calibration_factor & mask_of(16), 16);
    const std::int64_t coeff_b = sign_extend(qf, 16);

    // ---- sequential block
    if (rq.rst) {
      st.state = 0;
      st.calibration_factor = 128;
      st.current_freq = 100;
      st.cal_done = false;
      st.x = 0;
      st.y = 0;
      st.fb = 0;
    } else {
      st.state = next_state;
      if (prev_state == 1) {
        // RTL: both assignments read the PRE-edge calibration_factor, because
        // `current_freq <= calibration_factor * 2` is nonblocking.
        const std::uint64_t prev_calibration_factor = st.calibration_factor;
        if (st.current_freq < target) {
          st.calibration_factor = (prev_calibration_factor + 1) & mask_of(16);
        } else if (st.current_freq > target) {
          st.calibration_factor = (prev_calibration_factor - 1) & mask_of(16);
        }
        st.current_freq = (prev_calibration_factor * 2) & mask_of(16);
      }
      st.cal_done = (prev_state == 2);

      if (prev_state == 3) {
        // x <= audio_in - (fb * coeff_b >>> FRAC_BITS)
        // y <= (x * coeff_a >>> FRAC_BITS), fb <= y.  Every product is
        // truncated back to WIDTH by the assignment context, as in the RTL.
        // Verilog `*` is self-determined at max(L,R) = WIDTH bits, so the
        // product is truncated to WIDTH *before* the arithmetic shift.
        const std::int64_t shifted_b =
            wrap_signed(st.fb * coeff_b, P::kWidth) >> P::kFracBits;
        const std::int64_t next_x = wrap_signed(audio - wrap_signed(shifted_b, P::kWidth), P::kWidth);
        const std::int64_t shifted_a =
            wrap_signed(st.x * coeff_a, P::kWidth) >> P::kFracBits;
        const std::int64_t next_y = wrap_signed(shifted_a, P::kWidth);
        st.fb = st.y;
        st.x = next_x;
        st.y = next_y;
      } else {
        st.x = 0;
        st.y = 0;
        st.fb = 0;
      }
    }

    Response rsp;
    rsp.cal_done = st.cal_done;
    rsp.audio_out = static_cast<std::uint64_t>(st.y) & mask_of(P::kWidth);
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class HelmholtzResonatorArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  // One sample per transaction.
  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(HelmholtzResonatorArch);
  explicit HelmholtzResonatorArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    HelmholtzState state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = HelmholtzResonatorContractView<P>::step(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace helmholtz_resonator
}  // namespace cbb_sc
