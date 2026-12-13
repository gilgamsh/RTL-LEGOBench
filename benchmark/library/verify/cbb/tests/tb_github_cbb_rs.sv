`timescale 1ns/1ps

module tb_github_cbb_rs;
    logic clk = 0;
    logic rst_n = 0;
    logic [3:0] source_valid = 0;
    wire [3:0] source_ready;
    logic [31:0] source_data = 0;
    wire [3:0] sink_valid;
    logic [3:0] sink_ready = 0;
    wire [31:0] sink_data;
    genvar mode;

    always #5 clk = ~clk;

    generate for (mode = 0; mode < 4; mode = mode + 1) begin : g_mode
        cbb_rs #(.RS_MODE(mode), .PLD_W(8)) dut (
            .clk(clk), .rst_n(rst_n),
            .vld_s(source_valid[mode]), .rdy_s(source_ready[mode]),
            .pld_s(source_data[mode*8 +: 8]), .vld_m(sink_valid[mode]),
            .rdy_m(sink_ready[mode]), .pld_m(sink_data[mode*8 +: 8])
        );
    end endgenerate

    initial begin
        source_data = {8'hd3, 8'hc2, 8'hb1, 8'ha0};
        source_valid = 4'b0001;
        sink_ready = 4'b0000;
        #1;
        if (!sink_valid[0] || sink_data[7:0] !== 8'ha0 || source_ready[0])
            $fatal(1, "bypass mode mismatch while stalled");
        sink_ready[0] = 1'b1;
        #1 if (!source_ready[0]) $fatal(1, "bypass ready mismatch");

        repeat (2) @(posedge clk);
        #1 rst_n = 1'b1;

        @(negedge clk);
        source_valid[1] = 1'b1; source_data[15:8] = 8'h11; sink_ready[1] = 1'b0;
        @(posedge clk); #1;
        source_data[15:8] = 8'h22;
        if (!sink_valid[1] || sink_data[15:8] !== 8'h11 || source_ready[1])
            $fatal(1, "forward mode did not retain stalled payload");
        sink_ready[1] = 1'b1;
        @(posedge clk); #1;
        if (!sink_valid[1] || sink_data[15:8] !== 8'h22)
            $fatal(1, "forward mode replacement mismatch");
        source_valid[1] = 1'b0;
        @(posedge clk); #1;
        if (sink_valid[1]) $fatal(1, "forward mode did not drain");

        @(negedge clk);
        source_valid[2] = 1'b1; source_data[23:16] = 8'h33; sink_ready[2] = 1'b0;
        #1 if (!sink_valid[2] || !source_ready[2]) $fatal(1, "backward bypass mismatch");
        @(posedge clk); #1 source_valid[2] = 1'b0;
        if (!sink_valid[2] || sink_data[23:16] !== 8'h33 || source_ready[2])
            $fatal(1, "backward mode did not buffer payload");
        sink_ready[2] = 1'b1;
        @(posedge clk); #1;
        if (sink_valid[2]) $fatal(1, "backward mode did not drain");

        @(negedge clk);
        source_valid[3] = 1'b1; source_data[31:24] = 8'h44; sink_ready[3] = 1'b0;
        @(posedge clk); #1;
        source_data[31:24] = 8'h55;
        @(posedge clk); #1;
        if (!sink_valid[3] || sink_data[31:24] !== 8'h44 || source_ready[3])
            $fatal(1, "full mode two-entry buffering mismatch");
        source_valid[3] = 1'b0; sink_ready[3] = 1'b1;
        @(posedge clk); #1;
        if (!sink_valid[3] || sink_data[31:24] !== 8'h55)
            $fatal(1, "full mode ordering mismatch");
        @(posedge clk); #1;
        if (sink_valid[3]) $fatal(1, "full mode did not drain");
        $display("PASS: github_cbb_rs");
        $finish;
    end
endmodule
