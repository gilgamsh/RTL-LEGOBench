module cbb_ohot2bin #(
    parameter OHOT_W = 4
)(
     input wire [OHOT_W        -1:0] ohot
   ,output reg  [$clog2(OHOT_W)-1:0] bin
);

//signal define
integer i;

//main code
always @(*)begin
    bin = {$clog2(OHOT_W){1'b0}};
    for(i=0;i<OHOT_W;i=i+1)begin
        if(ohot[i])
            bin = i;
    end
end

endmodule