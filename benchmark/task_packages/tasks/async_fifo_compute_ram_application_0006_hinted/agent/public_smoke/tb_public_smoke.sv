`timescale 1ns/1ps
module tb;
  parameter DW=8, AW=2; localparam DEPTH=1<<AW;
  logic wclk=0,rclk=0,wrst_n=1,rrst_n=1,wen=0,ren=0;
  logic[DW-1:0] wdata=0,rdata,held; logic full,empty; 
  async_fifo #(.p_data_width(DW),.p_addr_width(AW)) dut(
    .i_wr_clk(wclk),.i_wr_rst_n(wrst_n),.i_wr_en(wen),.i_wr_data(wdata),.o_fifo_full(full),
    .i_rd_clk(rclk),.i_rd_rst_n(rrst_n),.i_rd_en(ren),.o_rd_data(rdata),.o_fifo_empty(empty));
always #5 wclk = ~wclk; always #7 rclk = ~rclk;
initial begin
  wrst_n=0; rrst_n=0; #1; if (full !== 1'b0 || empty !== 1'b1) $fatal(1, "reset");
  #10; wrst_n=1; rrst_n=1; @(negedge wclk); wdata=8'h5a; wen=1; @(negedge wclk); wen=0;
  repeat (4) @(posedge rclk); #1; if (empty !== 1'b0) $fatal(1, "write not visible");
  @(negedge rclk); ren=1; @(posedge rclk); #1; if (rdata !== 8'h5a) $fatal(1, "read"); ren=0;
  $display("async_fifo_compute_ram_application_0006 PASS"); $finish;
end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
