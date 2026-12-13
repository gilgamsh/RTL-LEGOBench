// SPDX-License-Identifier: MIT
//
// M_P companion for frozen library module `delete_node_binary_search_tree`.
//
// RTL:      benchmark/library/rtl/delete_node_binary_search_tree.sv
// Contract: benchmark/library/contracts/binary_search_tree_algorithms_0014.json
//
// Cycle-accurate companion. One `eval` per posedge (plus the asynchronous
// reset edge):
//
//   Tn.pre  : inputs sampled at the posedge; the delete relation is computed
//             by the RTL's always @* block from the pre-edge inputs
//   Tn.edge : the result registers commit from those pre-edge values
//   Tn.post : modified_*/complete_deletion/delete_invalid are driven from the
//             post-edge registers
//
// complete_deletion and delete_invalid are cleared every cycle, so they are
// one-cycle pulses.
#pragma once

#include <systemc>

#include <cstdint>

#include "../../common/cbb_sc_common.h"
#include "delete_node_binary_search_tree_params.h"

namespace cbb_sc {
namespace delete_node_binary_search_tree {

template <typename P = Params>
class DeleteNodeBstCycle : public sc_core::sc_module {
 public:
  sc_core::sc_in<bool> clk{"clk"};
  sc_core::sc_in<bool> reset{"reset"};
  sc_core::sc_in<bool> start{"start"};
  sc_core::sc_in<std::uint64_t> delete_key{"delete_key"};
  sc_core::sc_in<std::uint64_t> root{"root"};
  sc_core::sc_in<std::uint64_t> keys{"keys"};
  sc_core::sc_in<std::uint64_t> left_child{"left_child"};
  sc_core::sc_in<std::uint64_t> right_child{"right_child"};
  sc_core::sc_out<std::uint64_t> modified_keys{"modified_keys"};
  sc_core::sc_out<std::uint64_t> modified_left_child{"modified_left_child"};
  sc_core::sc_out<std::uint64_t> modified_right_child{"modified_right_child"};
  sc_core::sc_out<bool> complete_deletion{"complete_deletion"};
  sc_core::sc_out<bool> delete_invalid{"delete_invalid"};

  SC_HAS_PROCESS(DeleteNodeBstCycle);
  explicit DeleteNodeBstCycle(sc_core::sc_module_name name)
      : sc_core::sc_module(name) {
    SC_METHOD(eval);
    sensitive << clk.pos() << reset.pos();
  }

 private:
  void reset_all() {
    modified_keys_ = P::all_invalid_keys();
    modified_left_ = P::all_invalid_children();
    modified_right_ = P::all_invalid_children();
    complete_deletion_ = false;
    delete_invalid_ = false;
  }

  // The RTL's always @* delete relation, evaluated from pre-edge inputs.
  void compute_comb() {
    result_ = P::delete_key(keys.read(), left_child.read(), right_child.read(),
                            root.read() & P::kPtrMask, delete_key.read());
  }

  void update_regs() {
    complete_deletion_ = false;
    delete_invalid_ = false;
    if (start.read()) {
      if (result_.valid) {
        modified_keys_ = result_.keys;
        modified_left_ = result_.left;
        modified_right_ = result_.right;
        complete_deletion_ = true;
      } else {
        // The RTL drives the unmodified inputs back out.
        modified_keys_ = keys.read();
        modified_left_ = left_child.read();
        modified_right_ = right_child.read();
        delete_invalid_ = true;
      }
    }
  }

  void drive_outputs() {
    modified_keys.write(modified_keys_);
    modified_left_child.write(modified_left_);
    modified_right_child.write(modified_right_);
    complete_deletion.write(complete_deletion_);
    delete_invalid.write(delete_invalid_);
  }

  void eval() {
    if (reset.read()) {
      reset_all();
      drive_outputs();
      return;
    }
    compute_comb();
    update_regs();
    drive_outputs();
  }

  std::uint64_t modified_keys_ = 0;
  std::uint64_t modified_left_ = 0;
  std::uint64_t modified_right_ = 0;
  bool complete_deletion_ = false;
  bool delete_invalid_ = false;
  typename P::DelResult result_;
};

}  // namespace delete_node_binary_search_tree
}  // namespace cbb_sc
