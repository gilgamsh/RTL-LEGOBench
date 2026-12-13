`timescale 1ns/1ps
module tb;
  reg clk=0, reset_=0; reg [7:0] i_data=0, m_rd_data=0;
  wire [11:0] i_addr, m_addr; wire [7:0] m_wr_data; wire m_rd,m_wr,m_en;
  noobs_cpu dut(.clk,.reset_,.i_data,.i_addr,.m_rd_data,.m_wr_data,.m_addr,.m_rd,.m_wr,.m_en);
  always #5 clk=~clk;
    initial begin
    // Feed NOPs and observe only the instruction/data memory interface.
    repeat(2) @(posedge clk); #1;
    if (i_addr !== 0 || m_en !== 0) $fatal(1,"reset bus");
    @(negedge clk); reset_=1; i_data=8'h00;
    repeat(12) begin @(posedge clk); #1;
      if (m_en !== 0 || ^i_addr === 1'bx) $fatal(1,"NOP bus activity");
    end
    if (i_addr === 0) $fatal(1,"NOP fetch did not advance");
    $display("noobs_cpu_0002 public smoke PASS"); $finish;
  end
  initial begin #200000; $fatal(1,"public smoke timeout"); end
endmodule
