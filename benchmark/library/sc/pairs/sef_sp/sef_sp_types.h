// SPDX-License-Identifier: MIT
#pragma once
#include <systemc>
#include <array>
#include <deque>
#include <optional>
#include <algorithm>
#include <cassert>
#include "sef_sp_params.h"
namespace cbb_sc::sef_sp {
struct Input {
 unsigned rst_n=1,prd_pls=0,org_wen=0,org_ren=0,org_addr=0,org_wdat=0,mux_rdat=0,mux_rfix=0,cfg_ptrl_ena=1,cfg_fix_ena=1,cfg_mem_ena=1;
};
struct Output {unsigned org_rvld=0,org_rdat=0,mux_wen=0,mux_ren=0,mux_addr=0,mux_wdat=0,sts_ptrl_inc=0,sts_fix_inc=0,sts_fix_addr=0;};
}
