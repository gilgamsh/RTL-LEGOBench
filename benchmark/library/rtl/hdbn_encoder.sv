module hdbn_encoder #(
  parameter integer encoder_type = 3,
  parameter logic pulse_active_state = 1'b1
) (
  input logic reset_in,
  input logic clk_in,
  input logic clk_enable_in,
  input logic data_in,
  input logic output_gate_in,
  output logic p_out,
  output logic n_out
);
  localparam integer PIPE_DEPTH = 6;
  logic p_pipe [0:PIPE_DEPTH-1];
  logic n_pipe [0:PIPE_DEPTH-1];
  logic [$clog2(encoder_type+2)-1:0] zero_count;
  logic last_polarity;
  logic pulse_parity;

  assign p_out = output_gate_in
    ? (p_pipe[PIPE_DEPTH-1] ? pulse_active_state : ~pulse_active_state)
    : ~pulse_active_state;
  assign n_out = output_gate_in
    ? (n_pipe[PIPE_DEPTH-1] ? pulse_active_state : ~pulse_active_state)
    : ~pulse_active_state;

  always_ff @(posedge clk_in or posedge reset_in) begin : encoder_state
    if (reset_in) begin
      zero_count <= '0;
      last_polarity <= 1'b0; // zero selects a positive first mark
      pulse_parity <= 1'b0;
      for (int i = 0; i < PIPE_DEPTH; i++) begin
        p_pipe[i] <= 1'b0;
        n_pipe[i] <= 1'b0;
      end
    end else if (clk_enable_in) begin
      for (int i = PIPE_DEPTH-1; i > 0; i--) begin
        p_pipe[i] <= p_pipe[i-1];
        n_pipe[i] <= n_pipe[i-1];
      end
      p_pipe[0] <= 1'b0;
      n_pipe[0] <= 1'b0;

      if (data_in) begin
        // AMI mark: alternate polarity (positive is logic 1).
        p_pipe[0] <= ~last_polarity;
        n_pipe[0] <= last_polarity;
        last_polarity <= ~last_polarity;
        pulse_parity <= ~pulse_parity;
        zero_count <= '0;
      end else if (zero_count == encoder_type) begin
        // HDB3: odd mark parity uses 000V; even parity uses B00V.
        // HDB2/B3ZS always uses B0V. V repeats the preceding pulse.
        if ((encoder_type == 3) && pulse_parity) begin
          p_pipe[0] <= last_polarity;
          n_pipe[0] <= ~last_polarity;
        end else begin
          p_pipe[encoder_type] <= ~last_polarity;
          n_pipe[encoder_type] <= last_polarity;
          p_pipe[0] <= ~last_polarity;
          n_pipe[0] <= last_polarity;
          last_polarity <= ~last_polarity;
        end
        pulse_parity <= 1'b0;
        zero_count <= '0;
      end else begin
        zero_count <= zero_count + 1'b1;
      end
    end
  end
endmodule
