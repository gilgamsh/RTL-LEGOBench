`timescale 1ns/1ps

module tb_github_cbb_mux;
    logic clk = 0;
    logic rst_n = 0;
    logic [2:0] select_binary = 0;
    logic [4:0] select_onehot = 0;
    logic [39:0] bus = 0;
    wire [7:0] binary_payload;
    wire [7:0] onehot_payload;
    logic [3:0] valid_sources = 0;
    logic [31:0] source_payloads = 0;
    logic [7:0] source_qos = 0;
    wire [3:0] source_ready;
    wire output_valid;
    wire [7:0] output_payload;
    logic output_ready = 0;
    integer i;

    always #5 clk = ~clk;

    cbb_binmux #(.NUM(5), .SEL_W(3), .PLD_W(8)) u_binary (
        .sel(select_binary), .bus(bus), .pld(binary_payload)
    );
    cbb_busmux #(.NUM(5), .PLD_W(8)) u_onehot (
        .sel(select_onehot), .bus(bus), .pld(onehot_payload)
    );
    cbb_arbmux #(.ARB_MODE(0), .REQ_NUM(4), .PLD_W(8), .QOS_W(2)) u_arbmux (
        .clk(clk), .rst_n(rst_n), .vld_s(valid_sources), .pld_s(source_payloads),
        .qos_s(source_qos), .rdy_s(source_ready), .vld_m(output_valid),
        .pld_m(output_payload), .rdy_m(output_ready)
    );

    initial begin
        for (i = 0; i < 5; i = i + 1)
            bus[i*8 +: 8] = 8'h20 + i;
        for (i = 0; i < 5; i = i + 1) begin
            select_binary = i;
            select_onehot = 5'b1 << i;
            #1;
            if (binary_payload !== (8'h20 + i) || onehot_payload !== (8'h20 + i))
                $fatal(1, "mux selection mismatch at %0d", i);
        end
        select_onehot = 5'b00101;
        #1 if (onehot_payload !== (8'h20 | 8'h22))
            $fatal(1, "onehot OR behavior mismatch");

        repeat (2) @(posedge clk);
        #1 rst_n = 1'b1;
        source_payloads = {8'hd3, 8'hc2, 8'hb1, 8'ha0};
        valid_sources = 4'b1010;
        output_ready = 1'b0;
        #1;
        if (!output_valid || output_payload !== 8'hb1 || source_ready !== 0)
            $fatal(1, "arbmux stalled selection mismatch");
        output_ready = 1'b1;
        #1;
        if (source_ready !== 4'b0010)
            $fatal(1, "arbmux ready routing mismatch");
        $display("PASS: github_cbb_mux");
        $finish;
    end
endmodule
