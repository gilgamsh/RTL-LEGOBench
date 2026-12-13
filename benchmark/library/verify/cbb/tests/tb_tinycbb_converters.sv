`timescale 1ns/1ps

module tb_tinycbb_converters;
    logic clk = 0;
    logic rst_n = 1;
    logic [7:0] binary;
    wire [7:0] gray;
    wire [7:0] binary_roundtrip;
    logic [2:0] index;
    wire [7:0] onehot;
    wire [2:0] index_roundtrip;
    logic [63:0] ports;
    wire [7:0] mux_onehot;
    wire [7:0] mux_binary;
    integer i;
    integer j;

    always #5 clk = ~clk;

    bin2gray #(.BW(8), .REG_EN(1'b0)) u_b2g (
        .rst_n(rst_n), .clk(clk), .i_bin(binary), .o_gray(gray)
    );
    gray2bin #(.BW(8)) u_g2b (.i_gray(gray), .o_bin(binary_roundtrip));
    bin2onehot #(.OH_BW(8)) u_b2o (.bin(index), .oh(onehot));
    onehot2bin #(.OH_BW(8)) u_o2b (.oh(onehot), .bin(index_roundtrip));
    n2o #(.PNUM(8), .DWID(8), .SMODE("ONEHOT")) u_mux_oh (
        .sel(onehot), .np_dat(ports), .op_dat(mux_onehot)
    );
    n2o #(.PNUM(8), .DWID(8), .SMODE("BINARY")) u_mux_bin (
        .sel(index), .np_dat(ports), .op_dat(mux_binary)
    );

    initial begin
        binary = '0;
        index = '0;
        for (j = 0; j < 8; j = j + 1)
            ports[j*8 +: 8] = 8'h40 + j;

        for (i = 0; i < 256; i = i + 1) begin
            binary = i;
            #1;
            if (gray !== (i ^ (i >> 1)))
                $fatal(1, "binary-to-gray mismatch at %0d", i);
            if (binary_roundtrip !== i[7:0])
                $fatal(1, "gray roundtrip mismatch at %0d", i);
        end

        for (i = 0; i < 8; i = i + 1) begin
            index = i;
            #1;
            if (onehot !== (8'b1 << i))
                $fatal(1, "onehot mismatch at %0d", i);
            if (index_roundtrip !== i[2:0])
                $fatal(1, "onehot roundtrip mismatch at %0d", i);
            if (mux_onehot !== (8'h40 + i) || mux_binary !== (8'h40 + i))
                $fatal(1, "mux mismatch at %0d", i);
        end
        $display("PASS: tinycbb_converters");
        $finish;
    end
endmodule
