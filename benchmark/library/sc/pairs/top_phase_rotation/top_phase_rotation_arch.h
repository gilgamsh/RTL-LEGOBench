// SPDX-License-Identifier: MIT

//
// M_A companion for frozen library module `top_phase_rotation`.
//
// RTL: benchmark/library/rtl/top_phase_rotation.sv
// Contract: contracts/phase_rotation_0010.json
//
// Two lanes, each a gen_cos_sin_lut feeding a one-cycle phase_rotation.
// The LUT table is transcribed from the RTL, not recomputed.
#pragma once

#include <systemc>

#include <cstdint>
#include <ostream>

#include "../../common/cbb_sc_common.h"
#include "top_phase_rotation_params.h"

namespace cbb_sc {
namespace top_phase_rotation {

struct Request {
  std::uint64_t i_data_re = 0;
  std::uint64_t i_data_im = 0;
  std::uint64_t i_angle = 0;
};

struct Response {
  std::uint64_t o_data_re = 0;
  std::uint64_t o_data_im = 0;
};

// Architectural state: the RTL's registers, no clock attached.
struct State {
  std::uint64_t lane0_re = 0;
  std::uint64_t lane0_im = 0;
  std::uint64_t lane0_cos = 0;
  std::uint64_t lane0_sin = 0;
  std::uint64_t lane1_re = 0;
  std::uint64_t lane1_im = 0;
  std::uint64_t lane1_cos = 0;
  std::uint64_t lane1_sin = 0;
};

inline std::ostream& operator<<(std::ostream& os, const Request& rq) {
  os << "Request{"
     << "i_data_re=" << rq.i_data_re
     << "," "i_data_im=" << rq.i_data_im
     << "," "i_angle=" << rq.i_angle
     << "}";
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Response& rsp) {
  os << "Response{"
     << "o_data_re=" << rsp.o_data_re
     << "," "o_data_im=" << rsp.o_data_im
     << "}";
  return os;
}

// Contract-level functional view: advance the state by one enabled edge.
template <typename P = Params>
struct TopPhaseRotationContractView {
  static Response apply(State& st, const Request& rq) {
    const std::uint64_t i_data_re = rq.i_data_re;
    const std::uint64_t i_data_im = rq.i_data_im;
    const std::uint64_t i_angle = rq.i_angle;
    const std::uint64_t lane0_re = st.lane0_re;
    const std::uint64_t lane0_im = st.lane0_im;
    const std::uint64_t lane0_cos = st.lane0_cos;
    const std::uint64_t lane0_sin = st.lane0_sin;
    const std::uint64_t lane1_re = st.lane1_re;
    const std::uint64_t lane1_im = st.lane1_im;
    const std::uint64_t lane1_cos = st.lane1_cos;
    const std::uint64_t lane1_sin = st.lane1_sin;
    std::uint64_t lane0_re_next = lane0_re;
    std::uint64_t lane0_im_next = lane0_im;
    std::uint64_t lane0_cos_next = lane0_cos;
    std::uint64_t lane0_sin_next = lane0_sin;
    std::uint64_t lane1_re_next = lane1_re;
    std::uint64_t lane1_im_next = lane1_im;
    std::uint64_t lane1_cos_next = lane1_cos;
    std::uint64_t lane1_sin_next = lane1_sin;
    std::uint64_t o_data_re = 0;
    std::uint64_t o_data_im = 0;
    static constexpr std::uint16_t kCosSinLut[128][2] = {
         {0x100, 0x000}, {0x100, 0x00D}, {0x0FF, 0x019}, {0x0FD, 0x026}, {0x0FB, 0x032}, {0x0F8, 0x03E}, {0x0F5, 0x04A}, {0x0F1, 0x056},
         {0x0ED, 0x062}, {0x0E7, 0x06D}, {0x0E2, 0x079}, {0x0DC, 0x084}, {0x0D5, 0x08E}, {0x0CE, 0x098}, {0x0C6, 0x0A2}, {0x0BE, 0x0AC},
         {0x0B5, 0x0B5}, {0x0AC, 0x0BE}, {0x0A2, 0x0C6}, {0x098, 0x0CE}, {0x08E, 0x0D5}, {0x084, 0x0DC}, {0x079, 0x0E2}, {0x06D, 0x0E7},
         {0x062, 0x0ED}, {0x056, 0x0F1}, {0x04A, 0x0F5}, {0x03E, 0x0F8}, {0x032, 0x0FB}, {0x026, 0x0FD}, {0x019, 0x0FF}, {0x00D, 0x100},
         {0x000, 0x100}, {0x3F3, 0x100}, {0x3E7, 0x0FF}, {0x3DA, 0x0FD}, {0x3CE, 0x0FB}, {0x3C2, 0x0F8}, {0x3B6, 0x0F5}, {0x3AA, 0x0F1},
         {0x39E, 0x0ED}, {0x393, 0x0E7}, {0x387, 0x0E2}, {0x37C, 0x0DC}, {0x372, 0x0D5}, {0x368, 0x0CE}, {0x35E, 0x0C6}, {0x354, 0x0BE},
         {0x34B, 0x0B5}, {0x342, 0x0AC}, {0x33A, 0x0A2}, {0x332, 0x098}, {0x32B, 0x08E}, {0x324, 0x084}, {0x31E, 0x079}, {0x319, 0x06D},
         {0x313, 0x062}, {0x30F, 0x056}, {0x30B, 0x04A}, {0x308, 0x03E}, {0x305, 0x032}, {0x303, 0x026}, {0x301, 0x019}, {0x300, 0x00D},
         {0x300, 0x000}, {0x300, 0x3F3}, {0x301, 0x3E7}, {0x303, 0x3DA}, {0x305, 0x3CE}, {0x308, 0x3C2}, {0x30B, 0x3B6}, {0x30F, 0x3AA},
         {0x313, 0x39E}, {0x319, 0x393}, {0x31E, 0x387}, {0x324, 0x37C}, {0x32B, 0x372}, {0x332, 0x368}, {0x33A, 0x35E}, {0x342, 0x354},
         {0x34B, 0x34B}, {0x354, 0x342}, {0x35E, 0x33A}, {0x368, 0x332}, {0x372, 0x32B}, {0x37C, 0x324}, {0x387, 0x31E}, {0x393, 0x319},
         {0x39E, 0x313}, {0x3AA, 0x30F}, {0x3B6, 0x30B}, {0x3C2, 0x308}, {0x3CE, 0x305}, {0x3DA, 0x303}, {0x3E7, 0x301}, {0x3F3, 0x300},
         {0x000, 0x300}, {0x00D, 0x300}, {0x019, 0x301}, {0x026, 0x303}, {0x032, 0x305}, {0x03E, 0x308}, {0x04A, 0x30B}, {0x056, 0x30F},
         {0x062, 0x313}, {0x06D, 0x319}, {0x079, 0x31E}, {0x084, 0x324}, {0x08E, 0x32B}, {0x098, 0x332}, {0x0A2, 0x33A}, {0x0AC, 0x342},
         {0x0B5, 0x34B}, {0x0BE, 0x354}, {0x0C6, 0x35E}, {0x0CE, 0x368}, {0x0D5, 0x372}, {0x0DC, 0x37C}, {0x0E2, 0x387}, {0x0E7, 0x393},
         {0x0ED, 0x39E}, {0x0F1, 0x3AA}, {0x0F5, 0x3B6}, {0x0F8, 0x3C2}, {0x0FB, 0x3CE}, {0x0FD, 0x3DA}, {0x0FF, 0x3E7}, {0x100, 0x3F3},
    };

    auto lut = [&](std::uint64_t angle, std::uint64_t& cs, std::uint64_t& sn) {
      const std::uint64_t idx = angle & 0x7F;
      cs = kCosSinLut[idx][0];
      sn = kCosSinLut[idx][1];
    };

    // Lane 0 is the least-significant NBW_IN_DATA/NBW_ANG slice.
    const std::uint64_t angle0 = i_angle & mask_of(P::kNbwAng);
    const std::uint64_t angle1 = (i_angle >> P::kNbwAng) & mask_of(P::kNbwAng);
    std::uint64_t c0 = 0, s0 = 0, c1 = 0, s1 = 0;
    lut(angle0, c0, s0);
    lut(angle1, c1, s1);

    const std::uint64_t re0 = i_data_re & mask_of(P::kNbwInData);
    const std::uint64_t im0 = i_data_im & mask_of(P::kNbwInData);
    const std::uint64_t re1 = (i_data_re >> P::kNbwInData) & mask_of(P::kNbwInData);
    const std::uint64_t im1 = (i_data_im >> P::kNbwInData) & mask_of(P::kNbwInData);

    // phase_rotation registers data and the LUT outputs, then rotates.
    lane0_re_next = re0; lane0_im_next = im0; lane0_cos_next = c0; lane0_sin_next = s0;
    lane1_re_next = re1; lane1_im_next = im1; lane1_cos_next = c1; lane1_sin_next = s1;

    auto rotate = [&](std::uint64_t re, std::uint64_t im, std::uint64_t cs, std::uint64_t sn,
                      std::uint64_t& o_re, std::uint64_t& o_im) {
      const std::int64_t r = sign_extend(re, P::kNbwInData);
      const std::int64_t q = sign_extend(im, P::kNbwInData);
      const std::int64_t cv = sign_extend(cs, P::kNbwCos);
      const std::int64_t sv = sign_extend(sn, P::kNbwCos);
      const std::int64_t a = wrap_signed(cv * r, P::kNbwMult);
      const std::int64_t b = wrap_signed(sv * q, P::kNbwMult);
      const std::int64_t c = wrap_signed(sv * r, P::kNbwMult);
      const std::int64_t d = wrap_signed(cv * q, P::kNbwMult);
      o_re = static_cast<std::uint64_t>(wrap_signed(a - b, P::kNbwSum)) & mask_of(P::kNbwOutData);
      o_im = static_cast<std::uint64_t>(wrap_signed(c + d, P::kNbwSum)) & mask_of(P::kNbwOutData);
    };

    // Outputs come from the POST-edge registers.
    std::uint64_t or0 = 0, oi0 = 0, or1 = 0, oi1 = 0;
    rotate(lane0_re_next, lane0_im_next, lane0_cos_next, lane0_sin_next, or0, oi0);
    rotate(lane1_re_next, lane1_im_next, lane1_cos_next, lane1_sin_next, or1, oi1);
    o_data_re = or0 | (or1 << P::kNbwOutData);
    o_data_im = oi0 | (oi1 << P::kNbwOutData);
    st.lane0_re = lane0_re_next;
    st.lane0_im = lane0_im_next;
    st.lane0_cos = lane0_cos_next;
    st.lane0_sin = lane0_sin_next;
    st.lane1_re = lane1_re_next;
    st.lane1_im = lane1_im_next;
    st.lane1_cos = lane1_cos_next;
    st.lane1_sin = lane1_sin_next;
    Response rsp;
    rsp.o_data_re = o_data_re;
    rsp.o_data_im = o_data_im;
    return rsp;
  }
};

// SC wrapper: transactional boundary for architecture composition checks.
template <typename P = Params>
class TopPhaseRotationArch : public sc_core::sc_module {
 public:
  sc_core::sc_fifo_in<Request> req{"req"};
  sc_core::sc_fifo_out<Response> rsp{"rsp"};

  static constexpr int kLatencyCycles = 1;

  SC_HAS_PROCESS(TopPhaseRotationArch);
  explicit TopPhaseRotationArch(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_THREAD(run);
  }

 private:
  void run() {
    State state;
    while (true) {
      const Request rq = req.read();
      const Response rsp_value = TopPhaseRotationContractView<P>::apply(state, rq);
      wait(kLatencyCycles * sc_core::sc_time(10, sc_core::SC_NS));
      rsp.write(rsp_value);
    }
  }
};

}  // namespace top_phase_rotation
}  // namespace cbb_sc
