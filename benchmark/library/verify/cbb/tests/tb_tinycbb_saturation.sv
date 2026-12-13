`timescale 1ns/1ps

module tb_tinycbb_saturation;
    logic [5:0] unsigned_input;
    wire [3:0] unsigned_output;
    logic signed [5:0] signed_input;
    wire signed [3:0] signed_output;
    integer i;
    integer expected;

    u_sat #(.IW(6), .OW(4)) u_unsigned (.id(unsigned_input), .od(unsigned_output));
    s_sat #(.IW(6), .OW(4)) u_signed (.id(signed_input), .od(signed_output));

    initial begin
        for (i = 0; i < 64; i = i + 1) begin
            unsigned_input = i;
            #1;
            expected = (i > 15) ? 15 : i;
            if (unsigned_output !== expected[3:0])
                $fatal(1, "unsigned saturation mismatch at %0d", i);
        end
        for (i = -32; i < 32; i = i + 1) begin
            signed_input = i;
            #1;
            if (i > 7) expected = 7;
            else if (i < -8) expected = -8;
            else expected = i;
            if ($signed(signed_output) !== expected)
                $fatal(1, "signed saturation mismatch at %0d", i);
        end
        $display("PASS: tinycbb_saturation");
        $finish;
    end
endmodule
