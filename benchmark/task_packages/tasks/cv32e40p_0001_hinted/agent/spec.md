# cv32e40p_0001_hinted

Implement `cv32e40p_load_store_unit` in `top_interface.v`, preserving exact parameter, ports, widths, and active-low reset. Provide CBB LSU request/address/data/byte-enable behavior and expose five 16-bit performance counters. A request is counted as a store or load whenever `data_req_ex_i` is high; misaligned and nonzero atomic requests increment their respective counters, while each ungranted request cycle increments `stall_count`. Counters reset on the active-low reset edge. Preserve basic ready, busy, response, and error signaling semantics.

Use the task-specific heavy repository at its supplied sanitized commit as the
LSU baseline. Preserve its OBI datapath behavior while adding passive
monitoring. The frozen library contains `cv32e40p_lsu_monitor`; directly
instantiate it and do not modify library files.
