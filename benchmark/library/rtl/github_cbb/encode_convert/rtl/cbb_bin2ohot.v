module bin2ohot #(
    parameter BIN_W = 4
)(
     input wire [BIN_W   -1:0] bin
   ,output wire [2**BIN_W-1:0] ohot
);

//main code
assign ohot = {{(2**BIN_W-1){1'b0}}, 1'b1} << bin;

endmodule