# Min_Hamming_Distance_Finder_0003

Implement `Adaptive_Binary_Pattern_Classifier` with the exact parameterized
interface in `top_interface.v`. Select the closest packed reference by
Hamming distance, output its packed label, and use the lowest index on ties.
Also output `bitwise_features = input_query ^ (input_query >> 1)` and assert
`is_input_uniform` when all query bits are one. Preserve the specified
parameterized distance/index widths and combinational behavior. Reference and
label index `i` occupy the least-significant-first slices
`reference_data[i*BIT_WIDTH +: BIT_WIDTH]` and
`reference_labels[i*LABEL_WIDTH +: LABEL_WIDTH]`. The index output is one bit
wide when `REFERENCE_COUNT=1`. `BIT_WIDTH`, `REFERENCE_COUNT`, and
`LABEL_WIDTH` must each be at least 1. The design is purely combinational:
there is no clock or reset, and outputs track the current inputs after
combinational propagation.

The complete frozen benchmark library is available. Relevant reusable modules
are `Bit_Difference_Counter`, `Data_Reduction`, and `Bitwise_Reduction`;
instantiate or compose them without modifying frozen files.
