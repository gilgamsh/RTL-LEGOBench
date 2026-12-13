module async_fifo #(
  parameter p_data_width = 32,
  parameter p_addr_width = 16
) (
  input wire i_wr_clk, input wire i_wr_rst_n, input wire i_wr_en,
  input wire [p_data_width-1:0] i_wr_data, output wire o_fifo_full,
  input wire i_rd_clk, input wire i_rd_rst_n, input wire i_rd_en,
  output wire [p_data_width-1:0] o_rd_data, output wire o_fifo_empty
);
endmodule
