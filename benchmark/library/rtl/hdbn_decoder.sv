module hdbn_decoder #(
  parameter integer encoder_type = 3,
  parameter logic pulse_active_state = 1'b1
) (
  input logic reset_in,
  input logic clk_in,
  input logic clk_enable_in,
  input logic p_in,
  input logic n_in,
  output logic data_out,
  output logic code_error_out
);
  // Decoder latency is six enabled clock cycles, matching the encoder and
  // the public task contract.
  localparam integer PIPE_DEPTH = 6;
  logic data_pipe [0:PIPE_DEPTH-1];
  logic [$clog2(encoder_type+2)-1:0] zero_count;
  logic last_polarity;
  logic have_pulse;
  logic p_active, n_active, pulse_present, pulse_polarity;

  assign p_active = (p_in == pulse_active_state);
  assign n_active = (n_in == pulse_active_state);
  assign pulse_present = p_active ^ n_active;
  assign pulse_polarity = p_active;
  assign data_out = data_pipe[PIPE_DEPTH-1];

  always_ff @(posedge clk_in or posedge reset_in) begin : decoder_state
    if (reset_in) begin
      zero_count <= '0;
      last_polarity <= 1'b0;
      have_pulse <= 1'b0;
      code_error_out <= 1'b0;
      for (int i = 0; i < PIPE_DEPTH; i++) data_pipe[i] <= 1'b0;
    end else if (clk_enable_in) begin
      for (int i = PIPE_DEPTH-1; i > 0; i--) data_pipe[i] <= data_pipe[i-1];
      data_pipe[0] <= 1'b0;
      code_error_out <= 1'b0;

      if (p_active && n_active) begin
        code_error_out <= 1'b1;
        zero_count <= '0;
      end else if (pulse_present) begin
        if (!have_pulse) begin
          data_pipe[0] <= 1'b1;
        end else if (pulse_polarity == last_polarity) begin
          // A repeated polarity is a legal V only at the HDBn boundary.
          if (zero_count == encoder_type) begin
            data_pipe[0] <= 1'b0;
          end else if (zero_count == encoder_type-1) begin
            data_pipe[encoder_type] <= 1'b0; // remove the balance pulse
            data_pipe[0] <= 1'b0;
          end else begin
            code_error_out <= 1'b1;
            data_pipe[0] <= 1'b0;
          end
        end else begin
          data_pipe[0] <= 1'b1;
        end
        last_polarity <= pulse_polarity;
        have_pulse <= 1'b1;
        zero_count <= '0;
      end else if (have_pulse && (zero_count == encoder_type)) begin
        code_error_out <= 1'b1;
      end else begin
        if (zero_count < encoder_type+1) zero_count <= zero_count + 1'b1;
      end
    end
  end
endmodule
