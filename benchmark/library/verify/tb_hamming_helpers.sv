module tb_hamming_helpers;
  logic [3:0] reduction_bits;
  wire reduce_and, reduce_or, reduce_xor;
  wire reduce_nand, reduce_nor, reduce_xnor;
  logic one_bit;
  wire one_xor;
  logic [11:0] packed_data;
  wire [3:0] reduced_data;
  logic bit_a, bit_b;
  wire bit_count;
  logic [7:0] byte_a, byte_b;
  wire [3:0] byte_count;
  logic [16:0] wide_a, wide_b;
  wire [4:0] wide_count;

  Bitwise_Reduction #(.REDUCTION_OP(3'b000), .BIT_COUNT(4)) r_and
    (.input_bits(reduction_bits), .reduced_bit(reduce_and));
  Bitwise_Reduction #(.REDUCTION_OP(3'b001), .BIT_COUNT(4)) r_or
    (.input_bits(reduction_bits), .reduced_bit(reduce_or));
  Bitwise_Reduction #(.REDUCTION_OP(3'b010), .BIT_COUNT(4)) r_xor
    (.input_bits(reduction_bits), .reduced_bit(reduce_xor));
  Bitwise_Reduction #(.REDUCTION_OP(3'b011), .BIT_COUNT(4)) r_nand
    (.input_bits(reduction_bits), .reduced_bit(reduce_nand));
  Bitwise_Reduction #(.REDUCTION_OP(3'b100), .BIT_COUNT(4)) r_nor
    (.input_bits(reduction_bits), .reduced_bit(reduce_nor));
  Bitwise_Reduction #(.REDUCTION_OP(3'b101), .BIT_COUNT(4)) r_xnor
    (.input_bits(reduction_bits), .reduced_bit(reduce_xnor));
  Bitwise_Reduction #(.REDUCTION_OP(3'b010), .BIT_COUNT(1)) r_one
    (.input_bits(one_bit), .reduced_bit(one_xor));

  Data_Reduction #(.REDUCTION_OP(3'b010), .DATA_WIDTH(4), .DATA_COUNT(3)) data_xor
    (.data_in(packed_data), .reduced_data_out(reduced_data));
  Bit_Difference_Counter #(.BIT_WIDTH(1)) diff_one
    (.input_A(bit_a), .input_B(bit_b), .bit_difference_count(bit_count));
  Bit_Difference_Counter #(.BIT_WIDTH(8)) diff_byte
    (.input_A(byte_a), .input_B(byte_b), .bit_difference_count(byte_count));
  Bit_Difference_Counter #(.BIT_WIDTH(17)) diff_wide
    (.input_A(wide_a), .input_B(wide_b), .bit_difference_count(wide_count));

  initial begin
    reduction_bits = 0; one_bit = 0; packed_data = 0;
    bit_a = 0; bit_b = 0; byte_a = 0; byte_b = 0; wide_a = 0; wide_b = 0;
    #1;
    reduction_bits = 4'b1011; one_bit = 1'b1;
    packed_data = {4'b1010, 4'b0101, 4'b1111};
    bit_a = 0; bit_b = 1; byte_a = 8'haa; byte_b = 8'hab;
    wide_a = {17{1'b1}}; wide_b = 0;
    #1;
    if ({reduce_and, reduce_or, reduce_xor} !== 3'b011 ||
        {reduce_nand, reduce_nor, reduce_xnor} !== 3'b100)
      $fatal(1, "bitwise reduction operation mismatch base=%b comp=%b",
             {reduce_and, reduce_or, reduce_xor},
             {reduce_nand, reduce_nor, reduce_xnor});
    if (one_xor !== 1'b1 || reduced_data !== 4'b0000)
      $fatal(1, "reduction boundary/packing mismatch");
    if (bit_count !== 1 || byte_count !== 1 || wide_count !== 17)
      $fatal(1, "difference counter mismatch %0d %0d %0d",
             bit_count, byte_count, wide_count);
    $display("Hamming helpers PASS");
    $finish;
  end
endmodule
