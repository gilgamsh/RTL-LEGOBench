# hdbn_codec_0001_hinted

Implement `hdbn_top` in `top_interface.v` as a parameterized HDB3/HDB2 bipolar codec. Preserve the exact module name, parameters, ports, active-high asynchronous reset, clock-enable behavior, pulse-active-state convention, and six-cycle encoder/decoder pipeline semantics. HDB3 replaces four zero bits; HDB2/B3ZS replaces three. Encode AMI pulses with balance/violation markers, decode valid streams back to data, and assert `code_error_out` for simultaneous pulses, illegal violations, or excessive zero runs. `output_gate_in=0` drives both encoded outputs inactive. Helper modules may be added; do not modify frozen library files.

The frozen library provides the reusable `hdbn_encoder` and `hdbn_decoder`; instantiate them with the top-level parameters. Library files are immutable.
