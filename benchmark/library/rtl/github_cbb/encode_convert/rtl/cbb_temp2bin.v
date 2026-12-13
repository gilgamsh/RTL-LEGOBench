module cbb_temp2bin #(
    parameter TEMP_W = 7
)(
     input wire [TEMP_W          -1:0] temp
   ,output reg  [$clog2(TEMP_W+1)-1:0] bin
);

//temperature code -> binary code, for example:
//0000000->000
//0000001->001
//0000011->010
//0000111->011 ...

//signal define
integer i;
wire [TEMP_W:0] temp_tmp;

//main code
assign temp_tmp = {temp, 1'b1};
always @(*)begin
    bin = {$clog2(TEMP_W+1){1'b0}};
    for(i=0;i<TEMP_W+1;i=i+1)begin
        if(temp_tmp[i])
            bin = i;
    end
end

endmodule