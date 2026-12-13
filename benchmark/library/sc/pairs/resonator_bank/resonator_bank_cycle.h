// SPDX-License-Identifier: MIT

//
// M_P companion for frozen library module `resonator_bank`.
//
// RTL: benchmark/library/rtl/resonator_bank.sv
//
// Cycle-accurate companion.  Plain member variables are the registers;
// one SC_METHOD per posedge and rst_n negedge.
// The body below is a literal transcription of the RTL's sequential
// block, using the pre-edge register values.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "resonator_bank_params.h"

namespace cbb_sc {
namespace resonator_bank {

template <typename P = Params>
class ResonatorBankCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<std::uint64_t> rst{"rst"};
  sc_core::sc_in<std::uint64_t> calibrate{"calibrate"};
  sc_core::sc_in<std::uint64_t> audio_in{"audio_in"};
  sc_core::sc_in<std::uint64_t> base_freq{"base_freq"};
  sc_core::sc_in<std::uint64_t> q_factor{"q_factor"};
  sc_core::sc_in<std::uint64_t> mod_signal{"mod_signal"};
  sc_core::sc_out<std::uint64_t> cal_done_flags{"cal_done_flags"};
  sc_core::sc_out<std::uint64_t> audio_out{"audio_out"};

  SC_HAS_PROCESS(ResonatorBankCycle);
  explicit ResonatorBankCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos();
  }

 private:
  void eval() {
    const std::uint64_t rst = this->rst.read();
    const std::uint64_t calibrate = this->calibrate.read();
    const std::uint64_t audio_in = this->audio_in.read();
    const std::uint64_t base_freq = this->base_freq.read();
    const std::uint64_t q_factor = this->q_factor.read();
    const std::uint64_t mod_signal = this->mod_signal.read();
    const std::uint64_t l_state = l_state_;
    const std::uint64_t l_cf = l_cf_;
    const std::uint64_t l_curf = l_curf_;
    const std::uint64_t l_cd = l_cd_;
    const std::uint64_t l_x = l_x_;
    const std::uint64_t l_y = l_y_;
    const std::uint64_t l_fb = l_fb_;
    const std::uint64_t m_state = m_state_;
    const std::uint64_t m_cf = m_cf_;
    const std::uint64_t m_curf = m_curf_;
    const std::uint64_t m_cd = m_cd_;
    const std::uint64_t m_x = m_x_;
    const std::uint64_t m_y = m_y_;
    const std::uint64_t m_fb = m_fb_;
    const std::uint64_t h_state = h_state_;
    const std::uint64_t h_cf = h_cf_;
    const std::uint64_t h_curf = h_curf_;
    const std::uint64_t h_cd = h_cd_;
    const std::uint64_t h_x = h_x_;
    const std::uint64_t h_y = h_y_;
    const std::uint64_t h_fb = h_fb_;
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
    l_state_ = l_state_next;
    l_cf_ = l_cf_next;
    l_curf_ = l_curf_next;
    l_cd_ = l_cd_next;
    l_x_ = l_x_next;
    l_y_ = l_y_next;
    l_fb_ = l_fb_next;
    m_state_ = m_state_next;
    m_cf_ = m_cf_next;
    m_curf_ = m_curf_next;
    m_cd_ = m_cd_next;
    m_x_ = m_x_next;
    m_y_ = m_y_next;
    m_fb_ = m_fb_next;
    h_state_ = h_state_next;
    h_cf_ = h_cf_next;
    h_curf_ = h_curf_next;
    h_cd_ = h_cd_next;
    h_x_ = h_x_next;
    h_y_ = h_y_next;
    h_fb_ = h_fb_next;
    this->cal_done_flags.write(cal_done_flags);
    this->audio_out.write(audio_out);
  }

  std::uint64_t l_state_ = 0;
  std::uint64_t l_cf_ = 128;
  std::uint64_t l_curf_ = 100;
  std::uint64_t l_cd_ = 0;
  std::uint64_t l_x_ = 0;
  std::uint64_t l_y_ = 0;
  std::uint64_t l_fb_ = 0;
  std::uint64_t m_state_ = 0;
  std::uint64_t m_cf_ = 128;
  std::uint64_t m_curf_ = 100;
  std::uint64_t m_cd_ = 0;
  std::uint64_t m_x_ = 0;
  std::uint64_t m_y_ = 0;
  std::uint64_t m_fb_ = 0;
  std::uint64_t h_state_ = 0;
  std::uint64_t h_cf_ = 128;
  std::uint64_t h_curf_ = 100;
  std::uint64_t h_cd_ = 0;
  std::uint64_t h_x_ = 0;
  std::uint64_t h_y_ = 0;
  std::uint64_t h_fb_ = 0;
};

}  // namespace resonator_bank
}  // namespace cbb_sc
