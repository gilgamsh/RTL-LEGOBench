`timescale 1ns/1ps

module tb_github_cbb_cdc;
    logic src_clk = 0;
    logic dst_clk = 0;
    logic src_rst_n = 0;
    logic dst_rst_n = 0;
    logic level_in = 0;
    wire level_out;
    logic pulse_in = 0;
    wire pulse_out;
    logic data_valid = 0;
    logic [7:0] data_in = 0;
    wire data_valid_out;
    wire [7:0] data_out;
    integer pulse_count = 0;
    integer data_count = 0;

    always #5 src_clk = ~src_clk;
    always #7 dst_clk = ~dst_clk;
    always @(posedge dst_clk) begin
        if (pulse_out) pulse_count = pulse_count + 1;
        if (data_valid_out) data_count = data_count + 1;
    end

    cbb_cdc_dsync #(.SYNC_STAGE(3), .DATA_W(1), .RST_VAL(1'b0)) u_level (
        .clk(dst_clk), .rst_n(dst_rst_n), .sync_in(level_in), .sync_out(level_out)
    );
    cbb_cdc_pulse #(.SYNC_STAGE(2)) u_pulse (
        .src_clk(src_clk), .src_rstn(src_rst_n), .dst_clk(dst_clk), .dst_rstn(dst_rst_n),
        .src_pulse(pulse_in), .dst_pulse(pulse_out)
    );
    cbb_cdc_dmux #(.SYNC_STAGE(2), .DATA_W(8), .RST_VAL(8'h00)) u_data (
        .src_clk(src_clk), .src_rstn(src_rst_n), .dst_clk(dst_clk), .dst_rstn(dst_rst_n),
        .src_vld(data_valid), .src_data(data_in), .dst_vld(data_valid_out), .dst_data(data_out)
    );

    initial begin
        repeat (2) @(posedge src_clk);
        src_rst_n = 1'b1;
        repeat (2) @(posedge dst_clk);
        dst_rst_n = 1'b1;

        level_in = 1'b1;
        repeat (4) @(posedge dst_clk);
        #1 if (!level_out) $fatal(1, "level synchronizer latency/value mismatch");

        @(negedge src_clk); pulse_in = 1'b1;
        @(negedge src_clk); pulse_in = 1'b0;
        repeat (5) @(posedge dst_clk);
        #1 if (pulse_count != 1) $fatal(1, "pulse synchronizer count %0d", pulse_count);

        @(negedge src_clk); data_in = 8'ha6; data_valid = 1'b1;
        @(negedge src_clk); data_valid = 1'b0;
        repeat (6) @(posedge dst_clk);
        #1 if (data_count != 1 || data_out !== 8'ha6)
            $fatal(1, "data synchronizer mismatch count=%0d data=%h", data_count, data_out);

        dst_rst_n = 1'b0;
        repeat (2) @(posedge dst_clk);
        #1 if (pulse_out || data_valid_out || level_out)
            $fatal(1, "destination reset did not clear CDC outputs");
        $display("PASS: github_cbb_cdc");
        $finish;
    end
endmodule
