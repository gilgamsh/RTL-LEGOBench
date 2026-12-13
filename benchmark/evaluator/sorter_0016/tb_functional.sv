`timescale 1ns/1ps
module tb;
  parameter W = 8;
  logic clk = 0, rst = 0, start = 0;
  logic [8*W-1:0] bids = '0, asks = '0;
  logic match_valid, done, latency_error;
  logic [W-1:0] matched_price;

  order_matching_engine #(.PRICE_WIDTH(W)) dut(
    .clk, .rst, .start, .bid_orders(bids), .ask_orders(asks),
    .match_valid, .matched_price, .done, .latency_error
  );
  always #5 clk = ~clk;

  function automatic [8*W-1:0] pack(
    input integer a0, input integer a1, input integer a2, input integer a3,
    input integer a4, input integer a5, input integer a6, input integer a7
  );
    pack = {a7[W-1:0], a6[W-1:0], a5[W-1:0], a4[W-1:0],
            a3[W-1:0], a2[W-1:0], a1[W-1:0], a0[W-1:0]};
  endfunction

  task automatic run_case(
    input [8*W-1:0] b, input [8*W-1:0] a,
    input logic exp_match, input [W-1:0] exp_price
  );
    integer cycle;
    begin
      @(negedge clk); bids = b; asks = a; start = 1;
      @(posedge clk); #1; start = 0;
      for (cycle = 1; cycle < 21; cycle = cycle + 1) begin
        @(posedge clk); #1;
        if (done !== 1'b0) $fatal(1, "done early at cycle %0d", cycle);
      end
      @(posedge clk); #1;
      if (done !== 1'b1) $fatal(1, "done missing at cycle 21");
      if (latency_error !== 1'b0) $fatal(1, "unexpected latency_error");
      if (match_valid !== exp_match || matched_price !== exp_price)
        $fatal(1, "match failure valid=%0d price=%0d expected=%0d/%0d",
               match_valid, matched_price, exp_match, exp_price);
      @(posedge clk); #1;
      if (done !== 1'b0) $fatal(1, "done must be a one-cycle pulse");
    end
  endtask

  initial begin
    #1 rst = 1;
    #1;
    if (done !== 0 || match_valid !== 0 || matched_price !== 0 || latency_error !== 0)
      $fatal(1, "asynchronous reset failure");
    rst = 0;
    repeat (2) @(posedge clk);
    run_case(pack(40,80,20,70,60,30,10,50), pack(35,15,45,55,25,65,75,78), 1, 8'd15);
    run_case(pack(10,20,30,40,50,60,70,75), pack(80,90,95,85,88,82,91,87), 0, 8'd0);
    run_case(pack(0,0,0,0,0,0,0,255), pack(255,255,255,255,255,255,255,255), 1, 8'd255);
    $display("sorter_0016 W=%0d functional PASS", W);
    $finish;
  end
endmodule
