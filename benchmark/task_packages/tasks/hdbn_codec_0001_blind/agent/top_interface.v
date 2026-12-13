module hdbn_top #(
  parameter integer encoder_type = 3,
  parameter logic pulse_active_state = 1'b1
) (
  input logic reset_in, input logic clk_in, input logic clk_enable_in,
  input logic data_in, input logic output_gate_in,
  output logic p_out, output logic n_out,
  input logic p_in, input logic n_in,
  output logic data_out, output logic code_error_out
);
endmodule
