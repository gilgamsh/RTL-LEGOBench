`timescale 1ns/1ps
module tb;
  parameter integer NUM_LANES=4,DATA_WIDTH=8,REGISTER_OUTPUT=1,ENABLE_PARITY_CHECK=1,OP_MODE_WIDTH=2;
  parameter integer SWIZZLE_MAP_WIDTH=$clog2(NUM_LANES)+1;
  parameter logic [DATA_WIDTH-1:0] EXPECTED_CHECKSUM=8'hA5;
  localparam integer LATENCY=REGISTER_OUTPUT?3:2;
  logic clk=0,rst_n=1,bypass=0;
  logic [NUM_LANES*DATA_WIDTH-1:0] data_in,out,gout,expected_out;
  logic [NUM_LANES*SWIZZLE_MAP_WIDTH-1:0] mapping;
  logic [OP_MODE_WIDTH-1:0] mode;logic err,gerr;integer lane,cycle;
  swizzler_supervisor #(.NUM_LANES(NUM_LANES),.DATA_WIDTH(DATA_WIDTH),.REGISTER_OUTPUT(REGISTER_OUTPUT),.ENABLE_PARITY_CHECK(ENABLE_PARITY_CHECK),.OP_MODE_WIDTH(OP_MODE_WIDTH),.SWIZZLE_MAP_WIDTH(SWIZZLE_MAP_WIDTH),.EXPECTED_CHECKSUM(EXPECTED_CHECKSUM)) dut(.clk,.rst_n,.bypass,.data_in,.swizzle_map_flat(mapping),.operation_mode(mode),.final_data_out(out),.top_error(err));
  swizzler_supervisor_golden #(.NUM_LANES(NUM_LANES),.DATA_WIDTH(DATA_WIDTH),.REGISTER_OUTPUT(REGISTER_OUTPUT),.ENABLE_PARITY_CHECK(ENABLE_PARITY_CHECK),.OP_MODE_WIDTH(OP_MODE_WIDTH),.SWIZZLE_MAP_WIDTH(SWIZZLE_MAP_WIDTH),.EXPECTED_CHECKSUM(EXPECTED_CHECKSUM)) golden(.clk,.rst_n,.bypass,.data_in,.swizzle_map_flat(mapping),.operation_mode(mode),.final_data_out(gout),.top_error(gerr));
  always #5 clk=~clk;
  function automatic [DATA_WIDTH-1:0] reverse_bits(input logic [DATA_WIDTH-1:0] value);integer bit_index;begin for(bit_index=0;bit_index<DATA_WIDTH;bit_index=bit_index+1)reverse_bits[bit_index]=value[DATA_WIDTH-1-bit_index];end endfunction
  task automatic advance_and_compare;begin for(cycle=0;cycle<LATENCY;cycle=cycle+1)begin @(posedge clk);#1;if(out!==gout||err!==gerr)$fatal(1,"pipeline mismatch");end end endtask
  task automatic identity_map;begin for(lane=0;lane<NUM_LANES;lane=lane+1)mapping[lane*SWIZZLE_MAP_WIDTH +: SWIZZLE_MAP_WIDTH]=lane;end endtask
  initial begin
    data_in='0;mapping='0;mode='0;#1 rst_n=0;#1;if(out!=='0||err!==0)$fatal(1,"reset failed");@(negedge clk);rst_n=1;

    // Valid checksum, even parity, identity map, and final per-lane LSB inversion.
    bypass=0;identity_map();data_in='0;data_in[0 +: DATA_WIDTH]=reverse_bits(EXPECTED_CHECKSUM);mode=0;
    expected_out='0;expected_out[0 +: DATA_WIDTH]=EXPECTED_CHECKSUM;
    for(lane=0;lane<NUM_LANES;lane=lane+1)expected_out[lane*DATA_WIDTH]=~expected_out[lane*DATA_WIDTH];
    advance_and_compare();if(out!==expected_out||err!==0)$fatal(1,"valid checksum/output failed");

    // Non-identity remap verifies lane packing and bypass control.
    @(negedge clk);data_in='0;mapping='0;mode=1;
    for(lane=0;lane<NUM_LANES;lane=lane+1)begin data_in[lane*DATA_WIDTH +: DATA_WIDTH]=lane+1;mapping[lane*SWIZZLE_MAP_WIDTH +: SWIZZLE_MAP_WIDTH]=NUM_LANES-1-lane;end
    advance_and_compare();
    @(negedge clk);bypass=1;advance_and_compare();

    // Checksum-only error uses even-parity lane value 3.
    @(negedge clk);bypass=0;identity_map();data_in='0;data_in[0 +: DATA_WIDTH]=reverse_bits(DATA_WIDTH'(3));mode=2;
    advance_and_compare();if(err!==1)$fatal(1,"checksum error missing");

    // Odd lane parity is an error when enabled.
    if(ENABLE_PARITY_CHECK)begin
      @(negedge clk);data_in='0;
      data_in[0 +: DATA_WIDTH]=reverse_bits(DATA_WIDTH'(1));
      data_in[DATA_WIDTH +: DATA_WIDTH]=reverse_bits(EXPECTED_CHECKSUM^DATA_WIDTH'(1));
      advance_and_compare();if(err!==1)$fatal(1,"parity-only error missing");
    end

    // Invalid map remains an error even in bypass mode with otherwise-good data.
    @(negedge clk);bypass=1;data_in='0;data_in[0 +: DATA_WIDTH]=reverse_bits(EXPECTED_CHECKSUM);
    for(lane=0;lane<NUM_LANES;lane=lane+1)mapping[lane*SWIZZLE_MAP_WIDTH +: SWIZZLE_MAP_WIDTH]=NUM_LANES;
    advance_and_compare();if(err!==1)$fatal(1,"invalid-map error missing");

    @(negedge clk);#2 rst_n=0;#1;if(out!=='0||err!==0)$fatal(1,"mid-cycle reset failed");
    $display("swizzler_0005 functional PASS");$finish;
  end
endmodule
