# low_power_channel_0001

Implement `low_power_channel` with the exact parameterized interface in
`top_interface.v`. Provide an 8-entry default 8-bit synchronous FIFO with
ordered writes/reads, full/empty-safe behavior, and Q-channel low-power
handshake. `DEPTH` must be a power of two. Writes while full and reads while
empty are rejected without changing FIFO state. `reset` is active-high asynchronous; `qacceptn_o` resets high,
`qactive_o` resets low, and `wr_flush_o` asserts while a low-power request is
pending. The request is accepted (`qacceptn_o=0`) only after `wr_done_i` is
observed and the FIFO is empty.

The frozen library provides `sync_fifo` and `low_power_ctrl`. Directly
instantiate both modules; do not modify frozen library files.
