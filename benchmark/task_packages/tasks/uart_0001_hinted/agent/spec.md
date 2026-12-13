# uart_0001

Implement `uart_top` with the exact interface in `top_interface.v`.

- Transmit and receive 8-bit UART data LSB first. The serial idle and stop-bit
  level is high; a start bit is low.
- `i_baudrate` is the 16-bit 8x receive prescaler. An RX sample pulse occurs
  every `i_baudrate + 1` core clocks and a TX bit lasts
  `8 * (i_baudrate + 1)` core clocks.
- `i_parity_mode` is `2'b00` for no parity, `2'b01` for odd parity, and
  `2'b11` for even parity. `i_frame_mode` selects one stop bit when low and
  two stop bits when high.
- `i_tx_break_en` sends a zero data field and a low stop-bit position. RX must
  report the resulting zero frame with `o_rx_break` and `o_frame_err`.
- `i_lpbk_mode_en` selects the internal TX signal instead of `i_rx` as the RX
  source. Normal operation remains full duplex.
- `rstn` is the asynchronous active-low top reset. `i_tx_rst` and `i_rx_rst`
  are active-high per-direction resets. `i_tx_en` and `i_rx_en` control their
  respective engines; `o_tx_state` and `o_rx_state` report their enabled state.
- TX accepts `i_data` only when `i_data_valid && o_ready`. RX holds
  `o_data_valid`, `o_data`, `o_parity_err`, `o_frame_err`, and `o_rx_break`
  until `i_ready`; status describes the associated received byte.

The frozen library contains `areset_sync`, `baud_gen`, `cdc_sync`, `uart_tx`,
and `uart_rx`. You may directly instantiate them, or copy a helper into the
candidate and modify that local copy. Do not modify frozen library files.
