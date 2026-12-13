`timescale 1ns/1ps

module tb_github_cbb_arbiters;
    logic clk = 0;
    logic rst_n = 0;
    logic update = 0;
    logic [3:0] request = 0;
    logic [7:0] qos = 0;
    wire [3:0] grant_lsb;
    wire [3:0] grant_msb;
    wire [3:0] grant_rr;
    wire [3:0] grant_lru;
    wire [3:0] grant_qrr;
    wire [3:0] grant_wrap;
    logic [3:0] expected_lsb;
    logic [3:0] expected_msb;
    integer i;

    always #5 clk = ~clk;

    cbb_arb_sp #(.SP_MODE(0), .REQ_NUM(4)) u_lsb (.req(request), .grt(grant_lsb));
    cbb_arb_sp #(.SP_MODE(1), .REQ_NUM(4)) u_msb (.req(request), .grt(grant_msb));
    cbb_arb_rr #(.REQ_NUM(4)) u_rr (
        .clk(clk), .rst_n(rst_n), .upd(update), .req(request), .grt(grant_rr)
    );
    cbb_arb_lru #(.REQ_NUM(4)) u_lru (
        .clk(clk), .rst_n(rst_n), .upd(update), .req(request), .grt(grant_lru)
    );
    cbb_arb_qrr #(.REQ_NUM(4), .QOS_W(2)) u_qrr (
        .clk(clk), .rst_n(rst_n), .upd(update), .req(request), .qos(qos), .grt(grant_qrr)
    );
    cbb_arb_wrap #(.ARB_MODE(4), .REQ_NUM(4), .QOS_W(2)) u_wrap (
        .clk(clk), .rst_n(rst_n), .upd(update), .req(request), .qos(qos), .grt(grant_wrap)
    );

    task automatic accept_and_check(input logic [3:0] rr_expected,
                                    input logic [3:0] lru_expected,
                                    input logic [3:0] qrr_expected);
        begin
            @(negedge clk);
            #1;
            if (grant_rr !== rr_expected || grant_lru !== lru_expected ||
                    grant_qrr !== qrr_expected || grant_wrap !== qrr_expected)
                $fatal(1, "stateful arbiter mismatch rr=%b lru=%b qrr=%b", grant_rr, grant_lru, grant_qrr);
            update = 1'b1;
            @(posedge clk);
            #1 update = 1'b0;
        end
    endtask

    initial begin
        for (i = 0; i < 16; i = i + 1) begin
            request = i;
            expected_lsb = request & (~request + 1'b1);
            expected_msb = 0;
            if (request[3]) expected_msb = 4'b1000;
            else if (request[2]) expected_msb = 4'b0100;
            else if (request[1]) expected_msb = 4'b0010;
            else if (request[0]) expected_msb = 4'b0001;
            #1;
            if (grant_lsb !== expected_lsb || grant_msb !== expected_msb)
                $fatal(1, "strict-priority mismatch for %b", request);
        end

        request = 4'b1111;
        qos[1:0] = 1; qos[3:2] = 3; qos[5:4] = 3; qos[7:6] = 2;
        repeat (2) @(posedge clk);
        #1 rst_n = 1'b1;
        accept_and_check(4'b0001, 4'b0001, 4'b0010);
        accept_and_check(4'b0010, 4'b0010, 4'b0100);
        accept_and_check(4'b0100, 4'b0100, 4'b0010);
        accept_and_check(4'b1000, 4'b1000, 4'b0100);
        $display("PASS: github_cbb_arbiters");
        $finish;
    end
endmodule
