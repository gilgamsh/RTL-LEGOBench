`timescale 1ns/1ps

module tb_github_cbb_encoding;
    logic [3:0] binary;
    wire [15:0] onehot;
    wire [14:0] thermometer;
    wire [3:0] binary_from_gray;
    wire [3:0] binary_from_onehot;
    wire [3:0] binary_from_thermometer;
    logic [3:0] gray;
    integer i;

    bin2ohot #(.BIN_W(4)) u_onehot (.bin(binary), .ohot(onehot));
    cbb_bin2temp #(.BIN_W(4)) u_thermometer (.bin(binary), .temp(thermometer));
    cbb_gray2bin #(.BIN_W(4)) u_gray (.gray(gray), .bin(binary_from_gray));
    cbb_ohot2bin #(.OHOT_W(16)) u_onehot_back (.ohot(onehot), .bin(binary_from_onehot));
    cbb_temp2bin #(.TEMP_W(15)) u_thermometer_back (
        .temp(thermometer), .bin(binary_from_thermometer)
    );

    initial begin
        binary = 0;
        gray = 0;
        for (i = 0; i < 16; i = i + 1) begin
            binary = i;
            gray = i ^ (i >> 1);
            #1;
            if (onehot !== (16'b1 << i))
                $fatal(1, "onehot mismatch at %0d", i);
            if (thermometer !== ((15'b1 << i) - 1'b1))
                $fatal(1, "thermometer mismatch at %0d", i);
            if (binary_from_gray !== i[3:0] || binary_from_onehot !== i[3:0] ||
                    binary_from_thermometer !== i[3:0])
                $fatal(1, "roundtrip mismatch at %0d", i);
        end
        $display("PASS: github_cbb_encoding");
        $finish;
    end
endmodule
