module cbb_gray2bin #(
    parameter BIN_W = 8
)(
     input wire [BIN_W-1:0] gray
   ,output wire [BIN_W-1:0] bin
);

//signal define
genvar i;

//main code
assign bin[BIN_W-1] = gray[BIN_W-1];
generate
    for(i=BIN_W-2;i>=0;i=i-1)begin:G_BIN
        assign bin[i] = gray[i] ^ bin[i+1];
    end //END_G_BIN
endgenerate

endmodule