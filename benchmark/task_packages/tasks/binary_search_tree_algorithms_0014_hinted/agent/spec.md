# binary_search_tree_algorithms_0014_hinted

Implement `rtl/bst_operations.sv` with the interface in `top_interface.v`. On `start`, construct a binary search tree from the packed `data_in` array (`DATA_WIDTH`-bit keys, low slice first). Duplicate keys and the all-ones invalid key are invalid inputs. `operation=0` searches for `operation_key` and returns its zero-based in-order rank; `operation=1` deletes it. A leaf deletion invalidates the node and its parent pointer; a one-child deletion copies that child's key and pointers into the target slot and invalidates the child slot; a two-child deletion copies the in-order successor key and removes the successor. Delete operations return an invalid `key_position`.

Return the completion/invalid flags and the updated index-based key and child arrays. When `sort_after_operation` is high, return the in-order keys with unused slots filled by the invalid key; otherwise fill all of `out_sorted_data` with the invalid key.

Use all ones for invalid keys and child pointers. `complete_operation` is asserted only after construction, the selected operation, and any requested sort complete; missing keys or invalid input assert `operation_invalid`. Do not add pipeline stages between these done handoffs. `reset` is asynchronous active high.

The complete frozen benchmark library is available. Relevant reusable modules are `bst_tree_construct`, `search_binary_search_tree`, `delete_node_binary_search_tree`, and `binary_search_tree_sort`. You may instantiate or copy and modify them. Do not modify frozen library files.
