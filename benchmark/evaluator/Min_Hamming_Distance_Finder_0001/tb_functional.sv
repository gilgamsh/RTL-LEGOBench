`timescale 1ns/1ps
module tb;
  parameter BIT_WIDTH = 8;
  parameter REFERENCE_COUNT = 4;
  localparam INDEX_WIDTH = (REFERENCE_COUNT <= 1) ? 1 : $clog2(REFERENCE_COUNT);
  localparam COUNT_WIDTH = $clog2(BIT_WIDTH + 1);

  reg [BIT_WIDTH-1:0] input_query;
  reg [REFERENCE_COUNT*BIT_WIDTH-1:0] references;
  wire [INDEX_WIDTH-1:0] best_match_index;
  wire [COUNT_WIDTH-1:0] min_distance;
  reg [BIT_WIDTH-1:0] query_pattern;
  reg [REFERENCE_COUNT*BIT_WIDTH-1:0] packed_refs;

  Min_Hamming_Distance_Finder #(
    .BIT_WIDTH(BIT_WIDTH), .REFERENCE_COUNT(REFERENCE_COUNT)
  ) dut (.*);

  task automatic check(
    input [BIT_WIDTH-1:0] query,
    input [REFERENCE_COUNT*BIT_WIDTH-1:0] refs,
    input [INDEX_WIDTH-1:0] expected_index,
    input [COUNT_WIDTH-1:0] expected_distance
  );
    begin
      input_query = query;
      references = refs;
      #1;
      if (best_match_index !== expected_index ||
          min_distance !== expected_distance)
        $fatal(1, "mismatch BW=%0d RC=%0d idx=%0d/%0d dist=%0d/%0d",
               BIT_WIDTH, REFERENCE_COUNT, best_match_index, expected_index,
               min_distance, expected_distance);
    end
  endtask

  initial begin
    query_pattern = 0;
    query_pattern[0] = 1'b1;

    // Reference zero occupies the least-significant packed slice.
    packed_refs = {REFERENCE_COUNT{~query_pattern}};
    packed_refs[0 +: BIT_WIDTH] = query_pattern;
    check(query_pattern, packed_refs, 0, 0);

    // Highest valid index exercises packing and non-power-of-two RC widths.
    packed_refs = {REFERENCE_COUNT{~query_pattern}};
    packed_refs[(REFERENCE_COUNT-1)*BIT_WIDTH +: BIT_WIDTH] = query_pattern;
    check(query_pattern, packed_refs, REFERENCE_COUNT-1, 0);

    // All references at maximum distance: distance must represent BIT_WIDTH.
    packed_refs = {REFERENCE_COUNT{~query_pattern}};
    check(query_pattern, packed_refs, 0, BIT_WIDTH);

    if (REFERENCE_COUNT > 1) begin
      // Equal one-bit distances retain the lowest index.
      packed_refs = {REFERENCE_COUNT{~query_pattern}};
      packed_refs[0 +: BIT_WIDTH] = query_pattern ^ {{(BIT_WIDTH-1){1'b0}}, 1'b1};
      packed_refs[BIT_WIDTH +: BIT_WIDTH] =
          query_pattern ^ {{(BIT_WIDTH-1){1'b0}}, 1'b1};
      check(query_pattern, packed_refs, 0, 1);
    end

    if (REFERENCE_COUNT > 2) begin
      packed_refs = {REFERENCE_COUNT{~query_pattern}};
      packed_refs[BIT_WIDTH +: BIT_WIDTH] = query_pattern;
      check(query_pattern, packed_refs, 1, 0);
    end

    $display("Min_Hamming_Distance_Finder_0001 functional PASS BW=%0d RC=%0d",
             BIT_WIDTH, REFERENCE_COUNT);
    $finish;
  end
endmodule
