module jpeg_runlength_rzs (
    input  logic clk_in,
    input  logic reset_in,
    input  logic enable_in,
    input  logic [3:0] rlen_in,
    input  logic [3:0] size_in,
    input  logic signed [11:0] amp_in,
    input  logic den_in,
    input  logic dc_in,
    output logic [3:0] rlen_out,
    output logic [3:0] size_out,
    output logic signed [11:0] amp_out,
    output logic den_out,
    output logic dc_out
);
    // Registered event-preserving suppression stage. Invalid bubbles are
    // propagated as den_out=0; valid ZRL and EOB symbols remain distinct.
    always_ff @(posedge clk_in) begin
        if (reset_in) begin
            rlen_out <= 4'd0;
            size_out <= 4'd0;
            amp_out <= 12'sd0;
            den_out <= 1'b0;
            dc_out <= 1'b0;
        end else if (enable_in) begin
            rlen_out <= rlen_in;
            size_out <= size_in;
            amp_out <= amp_in;
            den_out <= den_in;
            dc_out <= dc_in;
        end
    end
endmodule
