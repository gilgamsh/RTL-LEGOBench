# i2c_0007_blind

Implement `async_fifo` in `top_interface.v`, preserving parameters `p_data_width` and `p_addr_width` and the exact dual-clock ports. Use Gray-coded read/write pointers with two-flop cross-domain synchronization. Writes occur on `i_wr_clk` when enabled and not full; reads occur on `i_rd_clk` when enabled and not empty, with registered read-data behavior. Resets are independent active-low resets per clock domain; reset flags to empty/full-safe values. FIFO depth is `2**p_addr_width`. Do not modify frozen library files.

The complete frozen benchmark library is available for reuse. Preserve the
FIFO behavior specified above; do not modify library files.
