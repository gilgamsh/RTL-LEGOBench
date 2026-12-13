# prbs_0001

Implement `scrambler_descrambler` with the exact parameterized interface in `top_interface.v`. The clocked design uses synchronous active-high `rst`. In normal mode (`CHECK_MODE=0`), generate the configured PRBS and XOR it with `data_in`; assert `valid_out` one cycle after each `valid_in`. When `bypass_scrambling` is asserted, forward the input unchanged with the same one-cycle latency. In checker mode (`CHECK_MODE=1`), report bitwise PRBS mismatches on `data_out` with the original two-cycle data and valid latency. Deassert `valid_out` for invalid pipeline slots. Increment `bit_count` by `WIDTH` for every valid input word and clear it on reset.

Require `WIDTH>=1`, `POLY_LENGTH>=2`, and
`1<=POLY_TAP<=POLY_LENGTH`. The all-ones LFSR seed is restored on the reset
edge. The frozen library provides `prbs_gen_check`; directly instantiate it
and do not modify frozen library files.
