# swizzler_0005

Implement `swizzler_supervisor` with the exact parameterized interface in `top_interface.v`. Use asynchronous active-low reset. For each lane, apply the supplied swizzle map (or preserve the lane when `bypass` is asserted), then perform the defined pipeline and per-byte bit reversal. Aggregate parity and invalid-map status with the XOR checksum against `EXPECTED_CHECKSUM`; invert the least-significant bit of each output lane as specified and assert `top_error` on any discrepancy.

Lane `i` occupies `data[i*DATA_WIDTH +: DATA_WIDTH]`, and map entry `i`
occupies `swizzle_map_flat[i*SWIZZLE_MAP_WIDTH +: SWIZZLE_MAP_WIDTH]`.
Compute the checksum by XORing all bit-reversed lane outputs before the final
LSB inversion. `final_data_out` is that lane data with bit 0 of
every lane inverted. `top_error` is parity error OR invalid mapping OR checksum
mismatch. With `REGISTER_OUTPUT=0`, an input appears after two rising edges;
with `REGISTER_OUTPUT=1`, it appears after three. Reset is asynchronous and
active-low. `NUM_LANES` must be at least 2 and `SWIZZLE_MAP_WIDTH` must be at
least `$clog2(NUM_LANES)+1`.

Directly instantiate the frozen `swizzler` module. Do not modify frozen library files.
