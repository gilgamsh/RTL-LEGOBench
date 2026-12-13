module tb_async_fifo_helpers;
    parameter AW = 1;
    localparam DW = 8;
    localparam DEPTH = 1 << AW;

    logic clk = 0;
    logic rst_n = 1;
    logic write_enable = 0;
    logic read_enable = 0;
    logic [AW:0] read_pointer_sync = '0;
    logic [AW:0] write_pointer_sync = '0;
    wire full;
    wire empty;
    wire [AW-1:0] write_address;
    wire [AW-1:0] read_address;
    wire [AW:0] write_gray;
    wire [AW:0] read_gray;

    logic [AW:0] read_gray_async = '0;
    logic [AW:0] write_gray_async = '0;
    wire [AW:0] read_gray_synced;
    wire [AW:0] write_gray_synced;

    logic memory_write_enable = 0;
    logic memory_read_enable = 0;
    logic memory_full = 0;
    logic [AW-1:0] memory_write_address = '0;
    logic [AW-1:0] memory_read_address = '0;
    logic [DW-1:0] memory_write_data = '0;
    wire [DW-1:0] memory_read_data;
    integer index;

    always #5 clk = ~clk;

    wptr_full #(.p_addr_width(AW)) write_pointer (
        .i_wr_clk(clk), .i_wr_rst_n(rst_n), .i_wr_en(write_enable),
        .i_rd_ptr_sync(read_pointer_sync), .o_fifo_full(full),
        .o_wr_bin_addr(write_address), .o_wr_grey_addr(write_gray)
    );
    rptr_empty #(.p_addr_width(AW)) read_pointer (
        .i_rd_clk(clk), .i_rd_rst_n(rst_n), .i_rd_en(read_enable),
        .i_wr_ptr_sync(write_pointer_sync), .o_fifo_empty(empty),
        .o_rd_bin_addr(read_address), .o_rd_grey_addr(read_gray)
    );
    read_to_write_pointer_sync #(.p_addr_width(AW)) read_synchronizer (
        .i_wr_clk(clk), .i_wr_rst_n(rst_n),
        .i_rd_grey_addr(read_gray_async), .o_rd_ptr_sync(read_gray_synced)
    );
    write_to_read_pointer_sync #(.p_addr_width(AW)) write_synchronizer (
        .i_rd_clk(clk), .i_rd_rst_n(rst_n),
        .i_wr_grey_addr(write_gray_async), .o_wr_ptr_sync(write_gray_synced)
    );
    fifo_memory #(.p_data_width(DW), .p_addr_width(AW)) memory (
        .i_wr_clk(clk), .i_wr_clk_en(memory_write_enable),
        .i_wr_addr(memory_write_address), .i_wr_data(memory_write_data),
        .i_wr_full(memory_full), .i_rd_clk(clk),
        .i_rd_clk_en(memory_read_enable), .i_rd_addr(memory_read_address),
        .o_rd_data(memory_read_data)
    );

    task automatic clock_edge;
        begin
            @(posedge clk);
            #1;
        end
    endtask

    initial begin
        #1 rst_n = 0;
        #1;
        if (full !== 1'b0 || empty !== 1'b1 ||
            read_gray_synced !== '0 || write_gray_synced !== '0)
            $fatal(1, "asynchronous reset outputs incorrect");
        @(negedge clk);
        rst_n = 1;

        read_gray_async = {AW+1{1'b1}};
        write_gray_async = {AW+1{1'b1}};
        clock_edge();
        if (read_gray_synced !== '0 || write_gray_synced !== '0)
            $fatal(1, "synchronizer bypassed first stage");
        clock_edge();
        if (read_gray_synced !== {AW+1{1'b1}} ||
            write_gray_synced !== {AW+1{1'b1}})
            $fatal(1, "synchronizer failed second-stage transfer");

        @(negedge clk);
        rst_n = 0;
        #1;
        rst_n = 1;
        write_enable = 1;
        for (index = 0; index < DEPTH; index = index + 1)
            clock_edge();
        if (!full)
            $fatal(1, "write pointer failed to assert full at depth");
        clock_edge();
        if (write_address !== '0 || !full)
            $fatal(1, "write pointer advanced while full");
        write_enable = 0;

        @(negedge clk);
        rst_n = 0;
        #1;
        rst_n = 1;
        write_pointer_sync = (DEPTH >> 1) ^ DEPTH;
        read_enable = 0;
        clock_edge();
        if (empty)
            $fatal(1, "read pointer failed to observe synchronized write pointer");
        read_enable = 1;
        for (index = 0; index < DEPTH; index = index + 1)
            clock_edge();
        if (!empty)
            $fatal(1, "read pointer failed to assert empty after depth reads");
        clock_edge();
        if (read_address !== '0 || !empty)
            $fatal(1, "read pointer advanced while empty");
        read_enable = 0;

        memory_write_address = '0;
        memory_write_data = 8'ha5;
        memory_write_enable = 1;
        memory_full = 0;
        clock_edge();
        memory_write_enable = 0;
        memory_read_address = '0;
        memory_read_enable = 1;
        clock_edge();
        if (memory_read_data !== 8'ha5)
            $fatal(1, "memory read/write mismatch");
        memory_write_data = 8'h5a;
        memory_write_enable = 1;
        memory_full = 1;
        clock_edge();
        memory_write_enable = 0;
        clock_edge();
        if (memory_read_data !== 8'ha5)
            $fatal(1, "memory wrote while full");

        $display("async FIFO helpers PASS AW=%0d", AW);
        $finish;
    end
endmodule
