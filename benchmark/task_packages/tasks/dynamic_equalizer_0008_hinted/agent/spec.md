# dynamic_equalizer_0008_hinted

Implement `equalizer_top` in `top_interface.v`. Preserve the parameter values,
ports, fixed-point widths, AWGN lookup-table behavior, adaptive complex FIR,
reset behavior, and coefficient-update semantics from the CBB task.

The top adds the indexed, scaled noise independently to real and imaginary
inputs, then feeds both into the adaptive equalizer. Use the CBB interface and
arithmetic semantics exactly. Noise lookup and arithmetic are signed
two's-complement; each output wraps to `DATA_WIDTH` bits. Preserve the
equalizer's reset and coefficient-update timing.

Directly instantiate two `awgn` blocks and one `dynamic_equalizer` from the
frozen library; `dynamic_equalizer` already composes `error_calc` and
`coeff_update` internally. Apply the same noise index and scale independently
to both input components. Do not modify supplied library files.
