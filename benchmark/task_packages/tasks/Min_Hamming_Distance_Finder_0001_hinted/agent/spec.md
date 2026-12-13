# Min_Hamming_Distance_Finder_0001

Implement the exact parameterized module in `top_interface.v`. Compute the
Hamming distance from `input_query` to every packed reference vector, select
the smallest distance, and return its index and distance combinationally.
Select the lowest index on ties. Defaults are `BIT_WIDTH=8` and
`REFERENCE_COUNT=4`. Reference index `i` occupies
`references[i*BIT_WIDTH +: BIT_WIDTH]` (reference 0 is least-significant).
The index output is one bit wide when `REFERENCE_COUNT=1`; otherwise it is
`$clog2(REFERENCE_COUNT)` bits wide. Both parameters must be at least 1. The
module is purely combinational and has no clock, reset, or sequential latency.

The frozen library provides `Bit_Difference_Counter`, `Data_Reduction`, and
`Bitwise_Reduction`. Directly instantiate these modules. Do not modify
library files.
