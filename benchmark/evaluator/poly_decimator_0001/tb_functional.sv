`timescale 1ns/1ps
module tb;
  parameter integer M=2;
  parameter integer TAPS=2;
  parameter integer COEFF_WIDTH=16;
  parameter integer DATA_WIDTH=16;
  localparam integer ACC_WIDTH=
      DATA_WIDTH+COEFF_WIDTH+(TAPS<=1?0:$clog2(TAPS));
  localparam integer OUTPUT_WIDTH=ACC_WIDTH+(M<=1?0:$clog2(M));
  localparam integer TOTAL_TAPS=M*TAPS;
  logic clk=0,arst_n=0,in_valid=0;
  logic [DATA_WIDTH-1:0] in_sample=0;
  wire in_ready,out_valid;
  wire [OUTPUT_WIDTH-1:0] out_sample;
  integer history[0:TOTAL_TAPS-1];
  integer i,p,t,cycles,latency_first,latency_second;
  longint unsigned expected;

  poly_decimator #(
    .M(M),.TAPS(TAPS),.COEFF_WIDTH(COEFF_WIDTH),.DATA_WIDTH(DATA_WIDTH)
  ) dut(.*);
  always #5 clk=~clk;

  task automatic accept(input integer value);
    integer h;
    begin
      while(!in_ready) @(posedge clk);
      @(negedge clk);in_sample=value;in_valid=1;
      @(posedge clk);#1;in_valid=0;
      for(h=TOTAL_TAPS-1;h>0;h=h-1)history[h]=history[h-1];
      history[0]=value;
    end
  endtask

  task automatic calculate_expected;
    begin
      expected=0;
      for(p=0;p<M;p=p+1)
        for(t=0;t<TAPS;t=t+1)
          expected=expected+history[p+t*M]*(p*TAPS+t+1);
    end
  endtask

  task automatic wait_and_check(output integer latency);
    begin
      calculate_expected();
      if(in_ready!==0)$fatal(1,"in_ready did not backpressure processing");
      cycles=0;
      while(!out_valid&&cycles<512) begin @(posedge clk);#1;cycles=cycles+1;end
      latency=cycles;
      if(cycles>=512||out_sample!==expected[OUTPUT_WIDTH-1:0])
        $fatal(1,"decimation mismatch M=%0d TAPS=%0d got=%0d expected=%0d latency=%0d",
               M,TAPS,out_sample,expected,cycles);
      @(posedge clk);#1;
      if(out_valid!==0||in_ready!==1)$fatal(1,"valid pulse/ready recovery mismatch");
    end
  endtask

  initial begin
    for(i=0;i<TOTAL_TAPS;i=i+1)history[i]=0;
    repeat(3)@(posedge clk);#1;
    if(in_ready!==0||out_valid!==0||out_sample!==0)
      $fatal(1,"asynchronous reset state mismatch");
    #2 arst_n=1;

    for(i=1;i<=M;i=i+1)accept(i*10);
    wait_and_check(latency_first);
    for(i=1;i<=M;i=i+1)accept((i+M)*10);
    wait_and_check(latency_second);
    if(latency_first!=latency_second)
      $fatal(1,"non-deterministic pipeline latency");

    // A gap in in_valid must not shift history or advance the decimation count.
    repeat(3)@(posedge clk);
    for(i=0;i<M;i=i+1)accept(i==M-1?7:0);
    wait_and_check(latency_second);

    // Active-low reset is asynchronous and clears held output immediately.
    #2 arst_n=0;#1;
    if(in_ready!==0||out_valid!==0||out_sample!==0)
      $fatal(1,"reset did not clear outputs asynchronously");

    $display("poly_decimator_0001 functional PASS M=%0d TAPS=%0d",M,TAPS);
    $finish;
  end
endmodule
