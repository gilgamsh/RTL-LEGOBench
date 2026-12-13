# cv32e40p_0001_blind

Implement `cv32e40p_load_store_unit` in `top_interface.v`, preserving exact parameter, ports, widths, and active-low reset. Provide CBB LSU request/address/data/byte-enable behavior and expose five 16-bit performance counters. A request is counted as a store or load whenever `data_req_ex_i` is high; misaligned and nonzero atomic requests increment their respective counters, while each ungranted request cycle increments `stall_count`. Counters reset on the active-low reset edge. Preserve basic ready, busy, response, and error signaling semantics.

Preserve OBI datapath behavior while adding passive monitoring; the monitor
must not modify or stall transactions. The complete frozen benchmark library
is available for reuse; do not modify library files.
