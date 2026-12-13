`timescale 1ns/1ps

module tb_tinycbb_crc;
    logic [7:0] data;
    logic [31:0] crc32;
    logic [15:0] crc16;
    wire [31:0] next_crc32;
    wire [15:0] next_crc16;
    logic [7:0] message [0:8];
    integer i;

    crc_calc #(.DW(8), .TYPE("CRC_32"), .FIRST("LSB"), .CW(32)) u_crc32 (
        .dat_cur(data), .crc_cur(crc32), .crc_nxt(next_crc32)
    );
    crc_calc #(.DW(8), .TYPE("CRC_CCITT"), .FIRST("MSB"), .CW(16)) u_crc16 (
        .dat_cur(data), .crc_cur(crc16), .crc_nxt(next_crc16)
    );

    initial begin
        message[0] = 8'h31; message[1] = 8'h32; message[2] = 8'h33;
        message[3] = 8'h34; message[4] = 8'h35; message[5] = 8'h36;
        message[6] = 8'h37; message[7] = 8'h38; message[8] = 8'h39;
        data = 0;
        crc32 = 32'hffffffff;
        crc16 = 16'hffff;
        for (i = 0; i < 9; i = i + 1) begin
            data = message[i];
            #1;
            crc32 = next_crc32;
            crc16 = next_crc16;
            #1;
        end
        if ((~crc32) !== 32'hcbf43926)
            $fatal(1, "CRC-32 check vector mismatch: %h", ~crc32);
        if (crc16 !== 16'h29b1)
            $fatal(1, "CRC-CCITT check vector mismatch: %h", crc16);
        $display("PASS: tinycbb_crc");
        $finish;
    end
endmodule
