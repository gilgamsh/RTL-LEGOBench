`timescale 1ns/1ps
module tb;
  logic clk=0, reset=0, start_stop=0;
  logic [5:0] seconds, minutes;
  logic hour, second_pulse, minute_pulse, hour_pulse, beep;
  integer ticks;
  dig_stopwatch_top #(.CLK_FREQ(2)) dut(.*);
  always #5 clk = ~clk;

  task automatic wait_second_pulse;
    integer timeout;
    begin
      timeout=0;
      while(second_pulse && timeout<4) begin
        @(posedge clk); #1; timeout=timeout+1;
      end
      while(!second_pulse && timeout<6) begin
        @(posedge clk); #1; timeout=timeout+1;
      end
      if(timeout==6) $fatal(1,"second pulse timeout");
    end
  endtask

  initial begin
    #1; reset=1; #1;
    if(seconds!==0 || minutes!==0 || hour!==0 || beep!==0) $fatal(1,"async reset failed");
    @(negedge clk); reset=0; start_stop=1;

    // Pause with a partially accumulated second; the divider must freeze.
    @(posedge clk); #1; start_stop=0;
    repeat(1) begin @(posedge clk); #1; end
    if(seconds!==0) $fatal(1,"pause changed time");
    start_stop=1;
    @(posedge clk); #1;
    if(!second_pulse) $fatal(1,"pause did not preserve partial divider");
    if(seconds!==1 || minutes!==0 || hour!==0) $fatal(1,"resume lost divider state");
    @(posedge clk); #1;
    if(second_pulse!==0 || minute_pulse!==0 || hour_pulse!==0) $fatal(1,"pulse wider than one clock");

    // Reach 00:01:00 and check simultaneous second/minute rollover pulses.
    for(ticks=1;ticks<60;ticks=ticks+1) wait_second_pulse();
    if(seconds!==0 || minutes!==1 || !minute_pulse) $fatal(1,"minute rollover failed");

    // Reach terminal 1:00:00. Beep is held until the next divider tick.
    for(ticks=60;ticks<3600;ticks=ticks+1) wait_second_pulse();
    if(seconds!==0 || minutes!==0 || hour!==1 || !hour_pulse || !beep)
      $fatal(1,"hour rollover failed");
    @(posedge clk); #1;
    if(!beep || second_pulse || minute_pulse || hour_pulse) $fatal(1,"beep hold/pulse width failed");
    @(posedge clk); #1;
    if(beep || seconds!==0 || minutes!==0 || hour!==1 || second_pulse || minute_pulse || hour_pulse)
      $fatal(1,"terminal saturation failed");

    // Reset must clear all observable state without a clock edge.
    @(negedge clk); #2; reset=1; #1;
    if(seconds!==0 || minutes!==0 || hour!==0 || second_pulse!==0 ||
       minute_pulse!==0 || hour_pulse!==0 || beep!==0) $fatal(1,"mid-cycle reset failed");
    $display("digital_stopwatch_0001 functional PASS"); $finish;
  end
endmodule
