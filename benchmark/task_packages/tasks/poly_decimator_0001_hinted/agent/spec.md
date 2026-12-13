# poly_decimator_0001

Implement `poly_decimator` with the exact parameterized interface in
`top_interface.v`. Defaults are `M=4`, `TAPS=8`,
`COEFF_WIDTH=16`, and `DATA_WIDTH=16`; all are positive. Accept a sample
only on `in_valid && in_ready`. After each group of `M` accepted samples,
filter the `TOTAL_TAPS=M*TAPS` newest samples and emit one `out_valid`
pulse. Backpressure inputs while the filter pipeline is processing.

For phase `p` and tap `t`, use history sample `p+t*M` and phase-major
coefficient `p*TAPS+t`. The deterministic default coefficient at index `i`
is `i+1`. `arst_n` is asynchronous active low and immediately clears
ready/valid/output state.

The complete frozen benchmark library is available. Relevant reusable modules
are `adder_tree`, `coeff_ram`, `poly_filter`, and `shift_register`.
Instantiate or adapt them without modifying frozen files.
