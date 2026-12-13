# systolic_array_0001

Implement `systolic_array` with the exact interface in `top_interface.v`. Use asynchronous active-high reset; reset must clear `y0`, `y1`, and `done`. Capture the four unsigned stationary weights on a rising edge while `load_weights` is high.

Launch an operation by presenting `x0` and `x1` and asserting `start`. Keep `start` high until `done` is observed. Produce registered outputs
`y0 = (x0*w00 + x1*w10) mod 2**DATA_WIDTH` and
`y1 = (x0*w01 + x1*w11) mod 2**DATA_WIDTH`.
Assert `done` when both outputs are valid, then hold `done` and the outputs stable while `start` remains high. Clear `done` after `start` is deasserted so another operation can begin. No exact completion cycle is required, but each operation must complete within 20 rising clock edges.

`DATA_WIDTH` must be at least 1. Arithmetic and ports are unsigned; each PE
and final output wrap modulo `2**DATA_WIDTH`. The frozen library provides
`weight_stationary_pe`; directly instantiate four PEs and do not modify
library files.
