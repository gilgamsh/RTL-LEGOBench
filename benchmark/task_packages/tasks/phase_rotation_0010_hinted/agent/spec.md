# phase_rotation_0010

Implement `phase_rotation_viterbi` with the exact parameterized interface in
`top_interface.v`. Use asynchronous active-low reset. Estimate carrier phase
from the fourth powers of signed I/Q inputs, divide/saturate the phase, and
rotate the delayed complex sample through the supplied LUT pipeline. Preserve
the fixed output width and synchronous processing semantics. While reset is
low, both outputs must be zero immediately. For every clock after reset, output
samples must match the supplied helper pipeline cycle-for-cycle; do not add or
remove latency. Signed inputs include the full `NBW_IN` range.

Directly instantiate the frozen `power4`, `phase_lut`, `saturation`,
`gen_cos_sin_lut`, `phase_rotation`, and `top_phase_rotation` modules. Do not
modify library files.
