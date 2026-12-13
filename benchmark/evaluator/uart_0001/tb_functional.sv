`timescale 1ns/1ps
module tb;
    localparam integer MAX_WAIT_CYCLES = 512;
    parameter integer BAUD_DIV = 1;
    localparam integer BIT_CYCLES = 8 * (BAUD_DIV + 1);

    logic clk = 1'b0;
    logic rstn = 1'b0;
    logic o_tx;
    logic i_rx;
    logic rx_drive = 1'b1;
    logic external_loop = 1'b0;
    logic [15:0] baud = BAUD_DIV;
    logic [1:0] parity = 2'b00;
    logic frame = 1'b0;
    logic lpbk = 1'b1;
    logic brk = 1'b0;
    logic txen = 1'b0;
    logic rxen = 1'b0;
    logic txrst = 1'b0;
    logic rxrst = 1'b0;
    logic [7:0] din = '0;
    logic dv = 1'b0;
    logic ready = 1'b0;
    logic oren;
    logic [7:0] dout;
    logic odv, txs, rxs, rb, pe, fe;

    assign i_rx = external_loop ? o_tx : rx_drive;
    always #5 clk = ~clk;

    uart_top dut(
        .clk, .rstn, .o_tx, .i_rx, .i_baudrate(baud),
        .i_parity_mode(parity), .i_frame_mode(frame),
        .i_lpbk_mode_en(lpbk), .i_tx_break_en(brk), .i_tx_en(txen),
        .i_rx_en(rxen), .i_tx_rst(txrst), .i_rx_rst(rxrst),
        .i_data(din), .i_data_valid(dv), .o_ready(oren), .o_data(dout),
        .o_data_valid(odv), .i_ready(ready), .o_tx_state(txs),
        .o_rx_state(rxs), .o_rx_break(rb), .o_parity_err(pe),
        .o_frame_err(fe)
    );

    task automatic wait_for_ready;
        integer cycles;
        begin
            cycles = 0;
            while (!oren && cycles < MAX_WAIT_CYCLES) begin
                @(posedge clk);
                cycles = cycles + 1;
            end
            if (!oren) $fatal(1, "timeout waiting for TX ready");
        end
    endtask

    task automatic wait_for_valid;
        integer cycles;
        begin
            cycles = 0;
            while (!odv && cycles < MAX_WAIT_CYCLES) begin
                @(posedge clk);
                cycles = cycles + 1;
            end
            if (!odv) $fatal(1, "timeout waiting for RX valid");
            #1;
        end
    endtask

    task automatic accept_rx;
        begin
            @(negedge clk);
            ready = 1'b1;
            @(negedge clk);
            ready = 1'b0;
            @(posedge clk);
            #1;
            if (odv) $fatal(1, "RX valid did not clear after ready");
        end
    endtask

    task automatic send_tx(input [7:0] value, input do_break);
        begin
            wait_for_ready();
            @(negedge clk);
            din = value;
            brk = do_break;
            dv = 1'b1;
            @(negedge clk);
            dv = 1'b0;
            brk = 1'b0;
        end
    endtask

    task automatic check_rx(
        input [7:0] expected_data,
        input expected_parity_error,
        input expected_frame_error,
        input expected_break
    );
        reg [7:0] held_data;
        reg held_pe, held_fe, held_rb;
        begin
            wait_for_valid();
            if (dout !== expected_data)
                $fatal(1, "RX data mismatch: got %02h expected %02h", dout, expected_data);
            if (pe !== expected_parity_error)
                $fatal(1, "parity status mismatch: got %b expected %b", pe, expected_parity_error);
            if (fe !== expected_frame_error)
                $fatal(1, "frame status mismatch: got %b expected %b", fe, expected_frame_error);
            if (rb !== expected_break)
                $fatal(1, "break status mismatch: got %b expected %b", rb, expected_break);
            held_data = dout;
            held_pe = pe;
            held_fe = fe;
            held_rb = rb;
            repeat (3) begin
                @(posedge clk);
                #1;
                if (!odv || dout !== held_data || pe !== held_pe || fe !== held_fe || rb !== held_rb)
                    $fatal(1, "RX result changed before ready");
            end
            accept_rx();
        end
    endtask

    task automatic tx_round_trip(
        input [7:0] value,
        input [1:0] parity_mode,
        input two_stops,
        input do_break,
        input expected_frame_error,
        input expected_break
    );
        begin
            parity = parity_mode;
            frame = two_stops;
            send_tx(value, do_break);
            check_rx(do_break ? 8'h00 : value, 1'b0, expected_frame_error, expected_break);
        end
    endtask

    function automatic parity_bit(input [7:0] value, input [1:0] mode);
        begin
            parity_bit = mode[1] ? ^value : ~^value;
        end
    endfunction

    task automatic drive_bit(input value);
        begin
            rx_drive = value;
            repeat (BIT_CYCLES) @(posedge clk);
        end
    endtask

    task automatic drive_rx_frame(
        input [7:0] value,
        input [1:0] parity_mode,
        input bad_parity,
        input bad_stop
    );
        integer bit_index;
        reg selected_parity;
        begin
            parity = parity_mode;
            frame = 1'b0;
            repeat (8) @(posedge clk);
            drive_bit(1'b0);
            for (bit_index = 0; bit_index < 8; bit_index = bit_index + 1)
                drive_bit(value[bit_index]);
            if (parity_mode[0]) begin
                selected_parity = parity_bit(value, parity_mode) ^ bad_parity;
                drive_bit(selected_parity);
            end
            drive_bit(bad_stop ? 1'b0 : 1'b1);
            rx_drive = 1'b1;
            repeat (BIT_CYCLES) @(posedge clk);
        end
    endtask

    initial begin
        integer cycles;
        repeat (4) @(posedge clk);
        rstn = 1'b1;
        repeat (4) @(posedge clk);
        if (txs || rxs) $fatal(1, "disabled state outputs asserted");

        txen = 1'b1;
        rxen = 1'b1;
        cycles = 0;
        while ((!txs || !rxs) && cycles < 16) begin
            @(posedge clk);
            cycles = cycles + 1;
        end
        if (!txs || !rxs) $fatal(1, "enable state outputs did not assert");

        lpbk = 1'b1;
        tx_round_trip(8'hA5, 2'b00, 1'b0, 1'b0, 1'b0, 1'b0);
        tx_round_trip(8'h37, 2'b01, 1'b0, 1'b0, 1'b0, 1'b0);
        tx_round_trip(8'hC3, 2'b11, 1'b1, 1'b0, 1'b0, 1'b0);
        tx_round_trip(8'h00, 2'b00, 1'b0, 1'b1, 1'b1, 1'b1);

        lpbk = 1'b0;
        external_loop = 1'b1;
        tx_round_trip(8'h5A, 2'b00, 1'b0, 1'b0, 1'b0, 1'b0);

        txen = 1'b0;
        external_loop = 1'b0;
        drive_rx_frame(8'h96, 2'b11, 1'b1, 1'b0);
        check_rx(8'h96, 1'b1, 1'b0, 1'b0);
        drive_rx_frame(8'h69, 2'b00, 1'b0, 1'b1);
        check_rx(8'h69, 1'b0, 1'b1, 1'b0);

        rxrst = 1'b1;
        repeat (2) @(posedge clk);
        if (rxs || odv) $fatal(1, "RX reset did not clear state");
        rxrst = 1'b0;
        txen = 1'b1;
        repeat (4) @(posedge clk);
        if (!txs) $fatal(1, "TX did not re-enable before direction reset test");
        txrst = 1'b1;
        repeat (2) @(posedge clk);
        if (txs || o_tx !== 1'b1) $fatal(1, "TX reset did not clear state/idle line");
        txrst = 1'b0;
        txen = 1'b1;
        repeat (4) @(posedge clk);

        $display("uart_0001 functional PASS");
        $finish;
    end
endmodule
