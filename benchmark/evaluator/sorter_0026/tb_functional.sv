`timescale 1ns/1ps
module tb;
  parameter W = 8;
  logic clk = 0, rst = 0, start = 0, breaker = 0;
  logic [8*W-1:0] bids = '0, asks = '0;
  logic match_valid, done;
  logic [W-1:0] matched_price;
  logic [8*W-1:0] random_bids,random_asks;
  logic [W-1:0] best_bid,best_ask;
  integer i,j;
  order_matching_engine #(.PRICE_WIDTH(W)) dut(.clk,.rst,.start,.circuit_breaker(breaker),.bid_orders(bids),.ask_orders(asks),.match_valid,.matched_price,.done);
  always #5 clk=~clk;
  function automatic [8*W-1:0] pack(input integer a0,input integer a1,input integer a2,input integer a3,input integer a4,input integer a5,input integer a6,input integer a7);
    pack={a7[W-1:0],a6[W-1:0],a5[W-1:0],a4[W-1:0],a3[W-1:0],a2[W-1:0],a1[W-1:0],a0[W-1:0]};
  endfunction
  task automatic run_case(input [8*W-1:0] b,input [8*W-1:0] a,input logic cb,input logic exp_match,input [W-1:0] exp_price);
    integer cycle; begin
      @(negedge clk); bids=b; asks=a; breaker=cb; start=1;
      @(posedge clk); #1; start=0; cycle=1;
      // All transaction inputs are captured with start.
      bids=~b;asks=~a;breaker=~cb;
      while(!done && cycle<30) begin @(posedge clk); #1; cycle=cycle+1; end
      if(!done || cycle!=13) $fatal(1,"latency failure cycles=%0d",cycle);
      if(match_valid!==exp_match || matched_price!==exp_price) $fatal(1,"match failure got=%0d/%0d expected=%0d/%0d",match_valid,matched_price,exp_match,exp_price);
      @(posedge clk); #1; if(done!==0) $fatal(1,"done must be one cycle");
    end endtask
  initial begin
    #1 rst=1; #1; if(done!==0||match_valid!==0||matched_price!==0) $fatal(1,"async reset failure"); rst=0; repeat(2)@(posedge clk);
    run_case(pack(42,74,10,21,108,53,95,106),pack(130,108,205,129,192,213,244,141),0,1,8'd108);
    run_case(pack(80,90,100,85,95,81,99,120),pack(70,75,60,65,64,68,66,72),1,0,0);
    run_case(pack(7,7,7,7,7,7,7,7),pack(7,7,7,7,7,7,7,7),0,1,8'd7);
    run_case(pack(0,0,0,0,0,0,0,255),pack(255,255,255,255,255,255,255,255),0,1,255);
    run_case(pack(1,2,3,4,5,6,7,8),pack(9,10,11,12,13,14,15,16),0,0,0);
    for(i=0;i<20;i=i+1) begin
      random_bids='0;random_asks='0;best_bid='0;best_ask={W{1'b1}};
      for(j=0;j<8;j=j+1) begin
        random_bids[j*W +: W]=$urandom;
        random_asks[j*W +: W]=$urandom;
        if(random_bids[j*W +: W]>best_bid)best_bid=random_bids[j*W +: W];
        if(random_asks[j*W +: W]<best_ask)best_ask=random_asks[j*W +: W];
      end
      run_case(random_bids,random_asks,0,best_bid>=best_ask,
               best_bid>=best_ask?best_bid:'0);
    end
    // Reset is asynchronous and immediately clears a completed match.
    #2 rst=1;#1;
    if(done!==0||match_valid!==0||matched_price!==0)$fatal(1,"async reset clear failure");
    $display("sorter_0026 W=%0d functional PASS",W); $finish;
  end
endmodule
