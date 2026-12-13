`timescale 1ns/1ps

module tb_github_cbb_idpool;
    logic clk = 0;
    logic rst_n = 0;
    logic allocate = 0;
    logic release_en = 0;
    logic [2:0] release_id = 0;
    wire available;
    wire [2:0] allocated_id;
    integer i;

    always #5 clk = ~clk;
    cbb_idpool #(.ID_N(8)) dut (
        .clk(clk), .rst_n(rst_n), .id_avail(available),
        .alloc_id_en(allocate), .alloc_id(allocated_id),
        .rls_id_en(release_en), .rls_id(release_id)
    );

    initial begin
        repeat (2) @(posedge clk);
        #1 rst_n = 1'b1;
        for (i = 0; i < 8; i = i + 1) begin
            @(negedge clk);
            #1 if (!available || allocated_id !== i[2:0])
                $fatal(1, "allocation order mismatch at %0d", i);
            allocate = 1'b1;
            @(posedge clk);
            #1 allocate = 1'b0;
        end
        @(negedge clk);
        #1 if (available) $fatal(1, "pool did not become full");

        release_id = 3; release_en = 1'b1;
        @(posedge clk); #1 release_en = 1'b0;
        @(negedge clk); #1;
        if (!available || allocated_id !== 3) $fatal(1, "released ID was not reused");
        allocate = 1'b1;
        @(posedge clk); #1 allocate = 1'b0;
        @(negedge clk); #1 if (available) $fatal(1, "pool did not refill");
        $display("PASS: github_cbb_idpool");
        $finish;
    end
endmodule
