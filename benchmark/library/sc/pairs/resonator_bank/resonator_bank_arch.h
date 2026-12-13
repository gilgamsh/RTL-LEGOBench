// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `resonator_bank`.
//
// RTL: benchmark/library/rtl/resonator_bank.sv
// Contract: contracts/helmholtz_0001.json
//
// Three helmholtz_resonator instances (low/mid/high) whose target
// frequencies are base_freq plus three slices of mod_signal, followed by
// a >>2 average of the three outputs.  Each instance is modelled
// independently, so the state duplication below mirrors the RTL hierarchy.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "resonator_bank_params.h"

namespace cbb_sc {
namespace resonator_bank {

struct Request {
  std::uint64_t rst = 0;
  std::uint64_t calibrate = 0;
  std::uint64_t audio_in = 0;
  std::uint64_t base_freq = 0;
  std::uint64_t q_factor = 0;
  std::uint64_t mod_signal = 0;
};

struct Response {
  std::uint64_t cal_done_flags = 0;
  std::uint64_t audio_out = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t l_state = 0;
  std::uint64_t l_cf = 128;
  std::uint64_t l_curf = 100;
  std::uint64_t l_cd = 0;
  std::uint64_t l_x = 0;
  std::uint64_t l_y = 0;
  std::uint64_t l_fb = 0;
  std::uint64_t m_state = 0;
  std::uint64_t m_cf = 128;
  std::uint64_t m_curf = 100;
  std::uint64_t m_cd = 0;
  std::uint64_t m_x = 0;
  std::uint64_t m_y = 0;
  std::uint64_t m_fb = 0;
  std::uint64_t h_state = 0;
  std::uint64_t h_cf = 128;
  std::uint64_t h_curf = 100;
  std::uint64_t h_cd = 0;
  std::uint64_t h_x = 0;
  std::uint64_t h_y = 0;
  std::uint64_t h_fb = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "rst=" << rq.rst
     << "," "calibrate=" << rq.calibrate
     << "," "audio_in=" << rq.audio_in
     << "," "base_freq=" << rq.base_freq
     << "," "q_factor=" << rq.q_factor
     << "," "mod_signal=" << rq.mod_signal
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "cal_done_flags=" << rsp.cal_done_flags
     << "," "audio_out=" << rsp.audio_out
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct ResonatorBankContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t rst = rq.rst;
    const std::uint64_t calibrate = rq.calibrate;
    const std::uint64_t audio_in = rq.audio_in;
    const std::uint64_t base_freq = rq.base_freq;
    const std::uint64_t q_factor = rq.q_factor;
    const std::uint64_t mod_signal = rq.mod_signal;
    const std::uint64_t l_state = st.l_state;
    const std::uint64_t l_cf = st.l_cf;
    const std::uint64_t l_curf = st.l_curf;
    const std::uint64_t l_cd = st.l_cd;
    const std::uint64_t l_x = st.l_x;
    const std::uint64_t l_y = st.l_y;
    const std::uint64_t l_fb = st.l_fb;
    const std::uint64_t m_state = st.m_state;
    const std::uint64_t m_cf = st.m_cf;
    const std::uint64_t m_curf = st.m_curf;
    const std::uint64_t m_cd = st.m_cd;
    const std::uint64_t m_x = st.m_x;
    const std::uint64_t m_y = st.m_y;
    const std::uint64_t m_fb = st.m_fb;
    const std::uint64_t h_state = st.h_state;
    const std::uint64_t h_cf = st.h_cf;
    const std::uint64_t h_curf = st.h_curf;
    const std::uint64_t h_cd = st.h_cd;
    const std::uint64_t h_x = st.h_x;
    const std::uint64_t h_y = st.h_y;
    const std::uint64_t h_fb = st.h_fb;
    std::uint64_t l_state_next = l_state;
    std::uint64_t l_cf_next = l_cf;
    std::uint64_t l_curf_next = l_curf;
    std::uint64_t l_cd_next = l_cd;
    std::uint64_t l_x_next = l_x;
    std::uint64_t l_y_next = l_y;
    std::uint64_t l_fb_next = l_fb;
    std::uint64_t m_state_next = m_state;
    std::uint64_t m_cf_next = m_cf;
    std::uint64_t m_curf_next = m_curf;
    std::uint64_t m_cd_next = m_cd;
    std::uint64_t m_x_next = m_x;
    std::uint64_t m_y_next = m_y;
    std::uint64_t m_fb_next = m_fb;
    std::uint64_t h_state_next = h_state;
    std::uint64_t h_cf_next = h_cf;
    std::uint64_t h_curf_next = h_curf;
    std::uint64_t h_cd_next = h_cd;
    std::uint64_t h_x_next = h_x;
    std::uint64_t h_y_next = h_y;
    std::uint64_t h_fb_next = h_fb;
    std::uint64_t cal_done_flags = 0;
    std::uint64_t audio_out = 0;
    auto helmholtz_step = [&](std::uint64_t st, std::uint64_t cf, std::uint64_t curf,
                              std::uint64_t cdl, std::uint64_t xx, std::uint64_t yy,
                              std::uint64_t fbb, std::uint64_t rst, std::uint64_t calibrate,
                              std::uint64_t target, std::uint64_t qf, std::uint64_t audio,
                              std::uint64_t& st_n, std::uint64_t& cf_n, std::uint64_t& curf_n,
                              std::uint64_t& cdl_n, std::uint64_t& xx_n, std::uint64_t& yy_n,
                              std::uint64_t& fbb_n) {
      const int prev_state = static_cast<int>(st & 3u);
      const std::uint64_t freq_error =
          (target > curf) ? (target - curf) : (curf - target);
      std::uint64_t error_percent = 0;
      if (target != 0) {
        error_percent = static_cast<std::uint64_t>(((freq_error * 100u) & 0xFFFFFFFFu) / target);
      }
      int next_state = prev_state;
      switch (prev_state) {
        case 0: if (calibrate != 0) next_state = 1; break;
        case 1:
          if ((target == 0) ||
              (error_percent < static_cast<std::uint64_t>(P::kCalTolerance)))
            next_state = 2;
          break;
        case 2: if (calibrate == 0) next_state = 3; break;
        case 3: if (calibrate != 0) next_state = 1; break;
        default: break;
      }
      const std::int64_t coeff_a = sign_extend(cf & mask_of(16), 16);
      const std::int64_t coeff_b = sign_extend(qf & mask_of(8), 16);

      if (rst != 0) {
        st_n = 0; cf_n = 128; curf_n = 100; cdl_n = 0;
        xx_n = 0; yy_n = 0; fbb_n = 0;
        return;
      }
      st_n = static_cast<std::uint64_t>(next_state);
      if (prev_state == 1) {
        const std::uint64_t prev_cf = cf & mask_of(16);
        if (curf < target) {
          cf_n = (prev_cf + 1) & mask_of(16);
        } else if (curf > target) {
          cf_n = (prev_cf - 1) & mask_of(16);
        } else {
          cf_n = prev_cf;
        }
        curf_n = (prev_cf * 2) & mask_of(16);
      } else {
        cf_n = cf; curf_n = curf;
      }
      cdl_n = (prev_state == 2) ? 1u : 0u;
      if (prev_state == 3) {
        const std::int64_t audio_s = sign_extend(audio, P::kWidth);
        const std::int64_t shifted_b = wrap_signed(fbb * coeff_b, P::kWidth) >> P::kFracBits;
        const std::int64_t next_x =
            wrap_signed(audio_s - wrap_signed(shifted_b, P::kWidth), P::kWidth);
        const std::int64_t shifted_a = wrap_signed(xx * coeff_a, P::kWidth) >> P::kFracBits;
        const std::int64_t next_y = wrap_signed(shifted_a, P::kWidth);
        fbb_n = yy;
        xx_n = static_cast<std::uint64_t>(next_x) & mask_of(P::kWidth);
        yy_n = static_cast<std::uint64_t>(next_y) & mask_of(P::kWidth);
      } else {
        xx_n = 0; yy_n = 0; fbb_n = 0;
      }
    };

    const std::uint64_t f_l = (base_freq + (mod_signal & mask_of(8))) & mask_of(16);
    const std::uint64_t f_m = (base_freq + ((mod_signal >> 2) & mask_of(8))) & mask_of(16);
    const std::uint64_t f_h = (base_freq + ((mod_signal >> 4) & mask_of(8))) & mask_of(16);

    helmholtz_step(l_state, l_cf, l_curf, l_cd, l_x, l_y, l_fb, rst, calibrate, f_l, q_factor,
                   audio_in, l_state_next, l_cf_next, l_curf_next, l_cd_next, l_x_next, l_y_next,
                   l_fb_next);
    helmholtz_step(m_state, m_cf, m_curf, m_cd, m_x, m_y, m_fb, rst, calibrate, f_m, q_factor,
                   audio_in, m_state_next, m_cf_next, m_curf_next, m_cd_next, m_x_next, m_y_next,
                   m_fb_next);
    helmholtz_step(h_state, h_cf, h_curf, h_cd, h_x, h_y, h_fb, rst, calibrate, f_h, q_factor,
                   audio_in, h_state_next, h_cf_next, h_curf_next, h_cd_next, h_x_next, h_y_next,
                   h_fb_next);

    cal_done_flags = ((h_cd_next & 1u) << 2) | ((m_cd_next & 1u) << 1) | (l_cd_next & 1u);
    const std::int64_t sl = sign_extend(l_y_next, P::kWidth) >> 2;
    const std::int64_t sm = sign_extend(m_y_next, P::kWidth) >> 2;
    const std::int64_t sh = sign_extend(h_y_next, P::kWidth) >> 2;
    audio_out = static_cast<std::uint64_t>(wrap_signed(sl + sm + sh, P::kWidth)) &
                mask_of(P::kWidth);
    st.l_state = l_state_next;
    st.l_cf = l_cf_next;
    st.l_curf = l_curf_next;
    st.l_cd = l_cd_next;
    st.l_x = l_x_next;
    st.l_y = l_y_next;
    st.l_fb = l_fb_next;
    st.m_state = m_state_next;
    st.m_cf = m_cf_next;
    st.m_curf = m_curf_next;
    st.m_cd = m_cd_next;
    st.m_x = m_x_next;
    st.m_y = m_y_next;
    st.m_fb = m_fb_next;
    st.h_state = h_state_next;
    st.h_cf = h_cf_next;
    st.h_curf = h_curf_next;
    st.h_cd = h_cd_next;
    st.h_x = h_x_next;
    st.h_y = h_y_next;
    st.h_fb = h_fb_next;
    Response rsp;
    rsp.cal_done_flags = cal_done_flags;
    rsp.audio_out = audio_out;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class ResonatorBankArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(ResonatorBankArch);
  explicit ResonatorBankArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = ResonatorBankContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace resonator_bank
}  // namespace cbb_sc
