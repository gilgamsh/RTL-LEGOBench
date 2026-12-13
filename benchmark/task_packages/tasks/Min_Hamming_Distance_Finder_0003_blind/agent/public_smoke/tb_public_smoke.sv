`timescale 1ns/1ps
module tb;
  parameter BIT_WIDTH=8;
  parameter REFERENCE_COUNT=8;
  parameter LABEL_WIDTH=4;
  localparam DIST_WIDTH=$clog2(BIT_WIDTH+1);
  localparam INDEX_WIDTH=(REFERENCE_COUNT<=1)?1:$clog2(REFERENCE_COUNT);
  reg [BIT_WIDTH-1:0] input_query;
  reg [REFERENCE_COUNT*BIT_WIDTH-1:0] reference_data;
  reg [REFERENCE_COUNT*LABEL_WIDTH-1:0] reference_labels;
  wire [LABEL_WIDTH-1:0] predicted_label;
  wire [DIST_WIDTH-1:0] min_distance;
  wire [INDEX_WIDTH-1:0] match_index;
  wire [BIT_WIDTH-1:0] bitwise_features;
  wire is_input_uniform;

  Adaptive_Binary_Pattern_Classifier #(
    .BIT_WIDTH(BIT_WIDTH),.REFERENCE_COUNT(REFERENCE_COUNT),
    .LABEL_WIDTH(LABEL_WIDTH)
  ) dut(.*);
  initial begin
    // Packed reference 2 matches F0; its label is C, F0 XOR 78 = 88.
    input_query=8'hF0; reference_data=0; reference_data[16+:8]=8'hF0;
    reference_labels=0; reference_labels[8+:4]=4'hC; #1;
    if (predicted_label !== 4'hC || min_distance !== 0 || match_index !== 2 ||
        bitwise_features !== 8'h88 || is_input_uniform !== 0) $fatal(1,"exact match and features");
    $display("Min_Hamming_Distance_Finder_0003 public smoke PASS"); $finish;
  end
endmodule
