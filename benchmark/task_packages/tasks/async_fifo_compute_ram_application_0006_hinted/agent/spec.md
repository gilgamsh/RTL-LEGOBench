# async_fifo_compute_ram_application_0006_hinted

Implement `rtl/async_fifo.sv` with the interface in `top_interface.v`. Build an asynchronous dual-clock FIFO using Gray-coded read/write pointers and two-flop cross-domain synchronization. `i_wr_en` writes `i_wr_data` on `i_wr_clk` when not full; `i_rd_en` reads on `i_rd_clk` when not empty. Resets are active-low independently in each clock domain. Assert `o_fifo_full` and `o_fifo_empty` according to the synchronized pointers; preserve FIFO ordering and registered read-data behavior from the supplied CBB RTL.

The frozen library provides `read_to_write_pointer_sync`, `write_to_read_pointer_sync`, `wptr_full`, `rptr_empty`, and `fifo_memory`. Directly instantiate these modules to build the candidate `async_fifo`; do not modify frozen library files.
