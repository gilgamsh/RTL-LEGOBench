module cbb_busmux #(
    parameter NUM   = 4
    ,         PLD_W = 32
)(
     input wire [NUM      -1:0] sel //ohot
   , input wire [NUM*PLD_W-1:0] bus    
   ,output wire [PLD_W    -1:0] pld
);

//signal define
genvar i, j;
wire [NUM-1:0] bus_vec [PLD_W-1:0];
//for example: NUM=3 PLD_W=4
//bus: 0001_1011_1101; sel: 010; pld: 1011
//bus_vec[3]: 011 & 010 = 010; pld[3]: 1
//bus_vec[2]: 001 & 010 = 000; pld[2]: 0
//bus_vec[1]: 010 & 010 = 010; pld[1]: 1
//bus_vec[0]: 111 & 010 = 010; pld[0]: 1

//main code       
generate
    for(j=0;j<PLD_W;j=j+1)begin:G_PLD_LOOP
        for(i=0;i<NUM;i=i+1)begin:G_NUM_LOOP
            assign bus_vec[j][i] = sel[i] & bus[i*PLD_W+j];
        end //END_G_NUM_LOOP
        assign pld[j] = |bus_vec[j];
    end //END_PLD_LOOP
endgenerate

endmodule