module event_array #(
  parameter integer NS_ROWS=4, parameter integer NS_COLS=4,
  parameter integer NBW_COL=2, parameter integer NBW_STR=8,
  parameter integer NS_EVT=8, parameter integer NBW_EVT=3
) (
  input logic clk, input logic rst_async_n,
  input logic [NBW_COL-1:0] i_col_sel,
  input logic [NS_ROWS*NS_COLS-1:0] i_en_overflow,
  input logic [NS_ROWS*NS_COLS*NS_EVT-1:0] i_event,
  input logic [NS_COLS*NBW_STR-1:0] i_data,
  input logic [NS_ROWS-1:0] i_bypass,
  input logic [NBW_EVT-1:0] i_raddr,
  output logic [NBW_STR-1:0] o_data
);
endmodule
