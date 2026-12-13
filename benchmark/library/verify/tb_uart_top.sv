`timescale 1ns/1ps
module tb_uart_top;
    logic clk = 1'b0;
    logic rstn = 1'b0;
    logic o_tx;
    logic i_rx = 1'b1;
    logic [15:0] i_baudrate = 16'd0;
    logic [1:0] i_parity_mode = 2'b00;
    logic i_frame_mode = 1'b0;
    logic i_lpbk_mode_en = 1'b1;
    logic i_tx_break_en = 1'b0;
    logic i_tx_en = 1'b0;
    logic i_rx_en = 1'b0;
    logic i_tx_rst = 1'b0;
    logic i_rx_rst = 1'b0;
    logic [7:0] i_data = '0;
    logic i_data_valid = 1'b0;
    logic o_ready;
    logic [7:0] o_data;
    logic o_data_valid;
    logic i_ready = 1'b0;
    logic o_tx_state, o_rx_state, o_rx_break, o_parity_err, o_frame_err;

    always #5 clk = ~clk;
    always @(posedge clk) i_rx <= o_tx;

    uart_top dut (
        .clk(clk), .rstn(rstn), .o_tx(o_tx), .i_rx(i_rx),
        .i_baudrate(i_baudrate), .i_parity_mode(i_parity_mode),
        .i_frame_mode(i_frame_mode), .i_lpbk_mode_en(i_lpbk_mode_en),
        .i_tx_break_en(i_tx_break_en), .i_tx_en(i_tx_en), .i_rx_en(i_rx_en),
        .i_tx_rst(i_tx_rst), .i_rx_rst(i_rx_rst), .i_data(i_data),
        .i_data_valid(i_data_valid), .o_ready(o_ready), .o_data(o_data),
        .o_data_valid(o_data_valid), .i_ready(i_ready), .o_tx_state(o_tx_state),
        .o_rx_state(o_rx_state), .o_rx_break(o_rx_break),
        .o_parity_err(o_parity_err), .o_frame_err(o_frame_err)
    );

    initial begin
        repeat (4) @(posedge clk);
        rstn = 1'b1;
        i_tx_rst = 1'b0;
        i_rx_rst = 1'b0;
        i_tx_en = 1'b1;
        i_rx_en = 1'b1;
        repeat (4) @(posedge clk);
        wait (o_ready);
        i_data = 8'hA5;
        i_data_valid = 1'b1;
        @(posedge clk);
        i_data_valid = 1'b0;
        repeat (160) @(posedge clk);
        $finish;
    end
endmodule
