// Evaluator-private oracle. This is not part of the agent-visible library view.
module phase_rotation_viterbi_golden #(
    parameter NBW_IN=8, parameter NBW_OUT=NBW_IN*4
) (
    input logic clk, input logic rst_async_n,
    input logic signed [NBW_IN-1:0] i_data_i,
    input logic signed [NBW_IN-1:0] i_data_q,
    output logic signed [NBW_OUT-1:0] o_data_i,
    output logic signed [NBW_OUT-1:0] o_data_q
);
    localparam NBW_POWER_SAT=6, NBW_PHASE=9, NBW_ANGLE=7;
    localparam NBW_ROTATION_OUT=NBW_IN+11;
    logic signed [NBW_OUT-1:0] i4,q4;
    logic signed [NBW_POWER_SAT-1:0] i4_sat,q4_sat;
    logic signed [NBW_PHASE-1:0] phase,phase_div4;
    logic signed [NBW_ANGLE-1:0] angle;
    logic signed [NBW_IN-1:0] i_delay,q_delay;
    logic signed [NBW_ROTATION_OUT-1:0] rotated_i,rotated_q;

    power4 #(.NBW_IN(NBW_IN),.NBW_OUT(NBW_OUT)) p4(
      .clk(clk),.rst_async_n(rst_async_n),.i_data_i(i_data_i),.i_data_q(i_data_q),
      .o_data_i(i4),.o_data_q(q4));
    saturation #(.NBW_IN(NBW_OUT),.NBW_OUT(NBW_POWER_SAT)) si(
      .i_data(i4),.o_data(i4_sat));
    saturation #(.NBW_IN(NBW_OUT),.NBW_OUT(NBW_POWER_SAT)) sq(
      .i_data(q4),.o_data(q4_sat));
    phase_lut #(.NBW_IN(NBW_POWER_SAT),.NBW_PHASE(NBW_PHASE)) pl(
      .i_data_i(i4_sat),.i_data_q(q4_sat),.o_phase(phase));
    always_comb phase_div4=$signed(phase)/4;
    saturation #(.NBW_IN(NBW_PHASE),.NBW_OUT(NBW_ANGLE)) sp(
      .i_data(phase_div4),.o_data(angle));
    always_ff @(posedge clk or negedge rst_async_n)
      if(!rst_async_n) begin i_delay<='0; q_delay<='0; end
      else begin i_delay<=i_data_i; q_delay<=i_data_q; end
    top_phase_rotation #(.NBW_ANG(NBW_ANGLE),.NBW_COS(10),.NBW_IN_DATA(NBW_IN),
      .NS_IN(1),.NBW_OUT_DATA(NBW_ROTATION_OUT)) rot(
      .clk(clk),.i_data_re(i_delay),.i_data_im(q_delay),.i_angle(angle),
      .o_data_re(rotated_i),.o_data_im(rotated_q));
    always_comb begin
      if(!rst_async_n) begin o_data_i='0; o_data_q='0; end
      else begin o_data_i=rotated_i; o_data_q=rotated_q; end
    end
endmodule
