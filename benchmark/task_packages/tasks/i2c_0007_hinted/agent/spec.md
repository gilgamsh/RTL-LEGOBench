# i2c_0007_hinted

Implement `async_fifo` in `top_interface.v`, preserving parameters `p_data_width` and `p_addr_width` and the exact dual-clock ports. Use Gray-coded read/write pointers with two-flop cross-domain synchronization. Writes occur on `i_wr_clk` when enabled and not full; reads occur on `i_rd_clk` when enabled and not empty, with registered read-data behavior. Resets are independent active-low resets per clock domain; reset flags to empty/full-safe values. FIFO depth is `2**p_addr_width`. Do not modify frozen library files.

The frozen library provides `fifo_memory`, `wptr_full`, `rptr_empty`, `read_to_write_pointer_sync`, and `write_to_read_pointer_sync`. Instantiate these helpers in the candidate `async_fifo`; do not modify frozen library files.

The supplied heavy repository remains task-specific source context; it is not
part of the shared library. Preserve the original FIFO behavior while using
the normalized, correct frozen library as reusable context.
