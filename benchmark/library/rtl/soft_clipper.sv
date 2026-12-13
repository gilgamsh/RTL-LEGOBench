module soft_clipper #(
    parameter WIDTH = 16
)(
    input logic signed [WIDTH-1:0] in_signal,
    output logic signed [WIDTH-1:0] out_signal
);
    localparam logic signed [WIDTH-1:0] CLIP_MAX = (WIDTH == 16) ? 16'sd20480 : ((1 <<< (WIDTH-2)));
    localparam logic signed [WIDTH-1:0] CLIP_MIN = -CLIP_MAX;
    logic signed [(2*WIDTH)-1:0] shaped;
    always_comb begin
        shaped = $signed(in_signal)
               - (($signed(in_signal) * $signed(in_signal)) >>> 10);
        if (in_signal > CLIP_MAX || shaped > CLIP_MAX)
            out_signal = CLIP_MAX;
        else if (in_signal < CLIP_MIN || shaped < CLIP_MIN)
            out_signal = CLIP_MIN;
        else
            out_signal = shaped[WIDTH-1:0];
    end
endmodule
