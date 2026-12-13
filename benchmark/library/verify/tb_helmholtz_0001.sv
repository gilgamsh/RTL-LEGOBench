`timescale 1ns/1ps
module tb;
    logic clk = 1'b0;
    logic rst = 1'b1;
    logic calibrate = 1'b0;
    logic signed [15:0] audio_in = '0;
    logic [15:0] base_freq = 16'd100;
    logic [7:0] q_factor = 8'd32;
    logic mod_enable = 1'b0;
    logic [2:0] cal_done_flags;
    logic signed [15:0] audio_out;

    always #5 clk = ~clk;

    helmholtz_top_module dut (
        .clk(clk), .rst(rst), .calibrate(calibrate), .audio_in(audio_in),
        .base_freq(base_freq), .q_factor(q_factor), .mod_enable(mod_enable),
        .cal_done_flags(cal_done_flags), .audio_out(audio_out)
    );

    initial begin
        repeat (2) @(posedge clk);
        rst = 1'b0;
        calibrate = 1'b1;
        repeat (20) @(posedge clk);
        if (cal_done_flags !== 3'b111)
            $fatal(1, "all resonator bands must report calibration done");
        calibrate = 1'b0;
        mod_enable = 1'b1;
        repeat (8) begin
            audio_in = $signed(audio_in + 16'sd257);
            @(posedge clk);
            if (audio_out > 16'sd20480 || audio_out < -16'sd20480)
                $fatal(1, "soft clipper output exceeded signed range");
        end
        $finish;
    end
endmodule
