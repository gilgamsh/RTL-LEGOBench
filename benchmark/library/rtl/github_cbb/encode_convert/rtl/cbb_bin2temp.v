module cbb_bin2temp #(
    parameter BIN_W = 3 
)(
     input wire [BIN_W   -1:0] bin 
   ,output wire [2**BIN_W-2:0] temp
);

//binary code -> temperature code, for example:
//bin=000->0000000; 
//bin=001->0000001; 
//bin=010->0000011; 
//bin=011->0000111; ...

//signal define
genvar i;

//main code
generate
    for(i=0;i<2**BIN_W-1;i=i+1)begin:G_TEMP_LOOP
        assign temp[i] = i < bin;
    end //END_G_TEMP_LOOP
endgenerate

endmodule