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

  Min_Hamming_Distance_Finder #(
    .BIT_WIDTH(BIT_WIDTH), .REFERENCE_COUNT(REFERENCE_COUNT)
  ) dut (.*);
  initial begin
    // Index 1 is one bit away; index 0 is two bits away.
    input_query=8'hA5; references={8'h00,8'hFF,8'hA4,8'hA6}; #1;
    if (best_match_index !== 1 || min_distance !== 1) $fatal(1,"nearest reference");
    references[7:0]=8'hA4; #1;
    if (best_match_index !== 0 || min_distance !== 1) $fatal(1,"lowest-index tie");
    $display("Min_Hamming_Distance_Finder_0001 public smoke PASS"); $finish;
  end
endmodule
