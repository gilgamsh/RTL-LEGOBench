`timescale 1ns/1ps
module tb;
  parameter CHANNELS=1;
  parameter USE_APP_CLK=0;
  parameter CHECK_ATTACH=1;
  reg clk=0, app_clk=0, rstn=0, dp=0, dn=0;
  reg [CHANNELS-1:0] out_ready=0, in_valid=0; reg [8*CHANNELS-1:0] in_data=0;
  wire [8*CHANNELS-1:0] out_data; wire [CHANNELS-1:0] out_valid,in_ready; wire [10:0] frame;
  wire configured,dp_pu,tx_en,dp_tx,dn_tx;
  integer timeout;
  usb_cdc #(.CHANNELS(CHANNELS),.USE_APP_CLK(USE_APP_CLK),.APP_CLK_FREQ(12)) dut(
    .clk_i(clk),.rstn_i(rstn),.app_clk_i(app_clk),.out_data_o(out_data),
    .out_valid_o(out_valid),.out_ready_i(out_ready),.in_data_i(in_data),
    .in_valid_i(in_valid),.in_ready_o(in_ready),.frame_o(frame),
    .configured_o(configured),.dp_pu_o(dp_pu),.tx_en_o(tx_en),
    .dp_tx_o(dp_tx),.dn_tx_o(dn_tx),.dp_rx_i(dp),.dn_rx_i(dn));
  always #1 clk=~clk; always #5 app_clk=~app_clk;
  initial begin
    #2;
    if(dp_pu!==0 || tx_en!==0 || frame!==0 || configured!==0 || out_valid!=='0)
      $fatal(1,"reset outputs wrong");
    #18;rstn=1;dp=1;dn=0;
    repeat(100) @(posedge clk);#1;
    if (^tx_en===1'bx || ^dp_tx===1'bx || ^dn_tx===1'bx || ^frame===1'bx ||
        ^configured===1'bx || ^in_ready===1'bx || ^out_valid===1'bx)
      $fatal(1,"unknown USB CDC output");
    if(configured!==0 || frame!==0 || in_ready!=={CHANNELS{1'b1}} || out_valid!=='0)
      $fatal(1,"initial CDC/FIFO state wrong channels=%0d async=%0d",CHANNELS,USE_APP_CLK);

    // Every channel must independently accept application input.
    in_data={CHANNELS{8'ha5}};in_valid={CHANNELS{1'b1}};timeout=0;
    while(in_ready==={CHANNELS{1'b1}} && timeout<100) begin @(posedge clk);#1;timeout=timeout+1;end
    if(timeout==100) $fatal(1,"IN FIFO never consumed valid input");
    in_valid='0;

    if(CHECK_ATTACH) begin
      #2000000;
      if(dp_pu!==1'b1) $fatal(1,"D+ pull-up did not assert after attach interval");
    end
    $display("usb_cdc_0002 functional PASS"); $finish;
  end
endmodule
