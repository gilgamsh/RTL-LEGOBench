# phase_rotation_0028

Implement `detect_sequence` using the exact parameterized interface in
`top_interface.v`. On an active-low asynchronous reset, clear detection and
pipeline state. When `i_valid & i_enable` is asserted, extract the 23-symbol
window beginning at `i_proc_pos`, correlate it against the polarity-selected
pilot sequence, compute correlation energy, and assert `o_proc_detected` after
exactly four rising edges when energy is greater than or equal to
`i_static_threshold`. Invalid or disabled inputs must not produce a detection.
`i_proc_pol=0` selects the H pilot and `i_proc_pol=1` selects the V pilot.
The packed sample at index `k` occupies bits
`[k*NBW_DATA_IN +: NBW_DATA_IN]`. This task requires `NS_PROC=23`,
`NS_PROC_OVERLAP=22`, `NBW_ENERGY=NBW_TH_PROC`, and a pilot-position width
large enough to represent `0..NS-1`.

Directly instantiate the frozen `correlate`, `adder_tree_2d`,
`adder_2d_layers`, and `cross_correlation` modules. Do not modify library files.
