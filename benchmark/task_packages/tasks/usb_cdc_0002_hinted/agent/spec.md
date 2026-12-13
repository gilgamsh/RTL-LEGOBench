# usb_cdc_0002_hinted

Implement `usb_cdc` with the exact parameters and ports in `top_interface.v`. It is a USB 2.0 full-speed CDC ACM device with application-side IN/OUT ready-valid FIFOs, control/bulk endpoints, USB PHY transmit/receive, frame tracking, configuration state, and D+/D− physical I/O. `rstn_i` is active-low asynchronous reset; `clk_i` runs at `12 MHz * BIT_SAMPLES`, and `app_clk_i` is the application clock. Preserve FIFO stability: valid data remains unchanged until consumed by ready. Do not modify frozen library files.

The frozen library provides the reusable SIE, PHY RX/TX, control endpoint,
bulk endpoint, and IN/OUT FIFO modules. Compose them into `usb_cdc`; library
files are immutable.
