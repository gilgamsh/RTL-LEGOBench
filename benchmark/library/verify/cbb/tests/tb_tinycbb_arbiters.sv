`timescale 1ns/1ps

module tb_tinycbb_arbiters;
    logic clk = 0;
    logic rst_n = 0;
    logic [3:0] req_sp;
    wire req_sp_exist;
    wire [2:0] gnt_sp_pos;
    wire [3:0] gnt_sp;
    logic [3:0] req_rr;
    logic schedule;
    wire req_rr_exist;
    wire [3:0] gnt_rr;
    wire [3:0] gnt_rr_held;
    logic [3:0] expected;
    integer i;

    always #5 clk = ~clk;

    arb_sp #(.PORT_NUM(4)) u_sp (
        .req(req_sp), .req_exist(req_sp_exist), .gnt_pos(gnt_sp_pos), .gnt(gnt_sp)
    );
    arb_rr #(.PORT_NUM(4)) u_rr (
        .rst_n(rst_n), .clk(clk), .req(req_rr), .req_exist(req_rr_exist),
        .sch_en(schedule), .gnt(gnt_rr), .gnt_hld(gnt_rr_held)
    );

    task automatic accept_expected(input logic [3:0] grant);
        begin
            @(negedge clk);
            #1;
            if (gnt_rr !== grant || !req_rr_exist)
                $fatal(1, "round-robin grant mismatch: got %b expected %b", gnt_rr, grant);
            schedule = 1'b1;
            @(posedge clk);
            #1;
            if (gnt_rr_held !== grant)
                $fatal(1, "held grant mismatch: got %b expected %b", gnt_rr_held, grant);
            schedule = 1'b0;
        end
    endtask

    initial begin
        req_sp = '0;
        req_rr = 4'b1111;
        schedule = 1'b0;
        for (i = 0; i < 16; i = i + 1) begin
            req_sp = i;
            expected = req_sp & (~req_sp + 1'b1);
            #1;
            if (gnt_sp !== expected || req_sp_exist !== (i != 0))
                $fatal(1, "strict-priority mismatch for %b", req_sp);
        end

        #11 rst_n = 1'b1;
        for (i = 0; i < 8; i = i + 1)
            accept_expected(4'b0001 << (i % 4));

        req_rr = 4'b1010;
        accept_expected(4'b0010);
        accept_expected(4'b1000);
        accept_expected(4'b0010);
        $display("PASS: tinycbb_arbiters");
        $finish;
    end
endmodule
