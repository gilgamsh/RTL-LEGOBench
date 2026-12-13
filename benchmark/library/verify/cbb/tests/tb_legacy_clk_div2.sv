`timescale 1ns/1ps

module tb_legacy_clk_div2;
    logic clk = 0;
    logic rst_n = 0;
    wire divided_clk;
    logic previous;
    integer i;

    always #5 clk = ~clk;
    clk_div2 dut (.clk_1x(clk), .rst_n(rst_n), .clk_0p5x(divided_clk));

    initial begin
        repeat (2) @(posedge clk);
        #1;
        if (divided_clk !== 1'b0) $fatal(1, "divider reset value mismatch");
        rst_n = 1'b1;
        @(posedge clk);
        #1;
        previous = divided_clk;
        for (i = 0; i < 8; i = i + 1) begin
            @(posedge clk);
            #1;
            if (divided_clk === previous)
                $fatal(1, "divider did not toggle at input edge %0d", i);
            previous = divided_clk;
        end
        rst_n = 1'b0;
        #1 if (divided_clk !== 1'b0) $fatal(1, "asynchronous reset mismatch");
        $display("PASS: legacy_clk_div2");
        $finish;
    end
endmodule
