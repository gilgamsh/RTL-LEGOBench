module awgn #(
    parameter DATA_WIDTH = 16,
    parameter LUT_SIZE = 16
) (
    input  logic [3:0] noise_index,
    input  logic signed [DATA_WIDTH-1:0] signal_in,
    input  logic signed [DATA_WIDTH-1:0] noise_scale,
    output logic signed [DATA_WIDTH-1:0] signal_out
);
    logic signed [DATA_WIDTH-1:0] noise_lut [0:LUT_SIZE-1];
    logic signed [2*DATA_WIDTH-1:0] scaled_noise;
    logic signed [2*DATA_WIDTH-1:0] signal_sum;

    always_comb begin
        noise_lut[ 0] =  16'sd2048;
        noise_lut[ 1] = -16'sd1024;
        noise_lut[ 2] =   16'sd128;
        noise_lut[ 3] = -16'sd3072;
        noise_lut[ 4] =  16'sd1024;
        noise_lut[ 5] = -16'sd2048;
        noise_lut[ 6] =  16'sd3072;
        noise_lut[ 7] =  -16'sd128;
        noise_lut[ 8] =     16'sd0;
        noise_lut[ 9] =   16'sd512;
        noise_lut[10] =  -16'sd512;
        noise_lut[11] =   16'sd256;
        noise_lut[12] =  -16'sd256;
        noise_lut[13] =   16'sd768;
        noise_lut[14] =  -16'sd768;
        noise_lut[15] =     16'sd0;
        scaled_noise = noise_lut[noise_index] * noise_scale;
        signal_sum = {{DATA_WIDTH{signal_in[DATA_WIDTH-1]}}, signal_in}
                   + (scaled_noise >>> 13);
        signal_out = signal_sum[DATA_WIDTH-1:0];
    end
endmodule
