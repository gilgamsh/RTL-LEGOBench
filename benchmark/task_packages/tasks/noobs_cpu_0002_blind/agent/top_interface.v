module noobs_cpu (
  input clk, input reset_, input [7:0] i_data, output [11:0] i_addr,
  input [7:0] m_rd_data, output [7:0] m_wr_data, output [11:0] m_addr,
  output m_rd, output m_wr, output m_en
`ifdef SYNTHESIS_DEBUG
  , output [7:0] REG0, REG1, REG2, REG3, output [7:0] REG_WR_DATA,
  output [1:0] REG_WR_SEL, output REG_WR_EN
`endif
);
endmodule
