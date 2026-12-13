`timescale 1ns/1ps
module tb;
  localparam W=16; reg clk=0,rst=0,start=0,circuit_breaker=0; reg [8*W-1:0] bid_orders=0,ask_orders=0;
  wire match_valid,done; wire [W-1:0] matched_price;
  order_matching_engine #(.PRICE_WIDTH(W)) dut(.clk,.rst,.start,.circuit_breaker,.bid_orders,.ask_orders,.match_valid,.matched_price,.done);
  always #5 clk=~clk;
    initial begin
    #1 rst=1; #1;
    if ({done,match_valid,matched_price} !== 0) $fatal(1,"reset");
    // This variant reports the highest bid, 20.
    @(negedge clk); rst=0; bid_orders={8{16'd20}}; ask_orders={8{16'd15}}; start=1;
    @(posedge clk); #1; start=0;
    repeat(11) begin @(posedge clk); #1; if (done !== 0) $fatal(1,"early done"); end
    @(posedge clk); #1;
    if (done !== 1 || match_valid !== 1 || matched_price !== 20) $fatal(1,"match at edge 13");
    $display("sorter_0026 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
