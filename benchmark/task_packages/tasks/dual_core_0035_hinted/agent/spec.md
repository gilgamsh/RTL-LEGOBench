# dual_core_0035_hinted

Implement `usb` with the exact interface in `top_interface.v`. It is a USB
1.1 full-speed device protocol engine: decode receive packets, generate
transmit packets and handshakes, track endpoint/direction/setup state, and
exchange payload bytes through `data_in`, `data_out`, and `data_strobe`.
`clk_48` is the 48 MHz clock and `rst_n` is asynchronous active low.

Recognize a bus reset after SE0 is continuously present for at least 2.5 us.
`handshake=2'b00` is ACK, `01` means no handshake, `10` NAK, and `11`
STALL. Keep every output binary and idle-safe during reset and while no
transaction is active.

The complete frozen benchmark library and pinned heavy context are available.
Relevant reusable modules include `usb_recv`, `usb_tx`, `usb_recv_sm`,
`usb_reset_detect`, the USB CRC/NRZI/bit-stuff/sync utilities, and endpoint
controllers. Compose them under the required top; do not modify frozen files.
