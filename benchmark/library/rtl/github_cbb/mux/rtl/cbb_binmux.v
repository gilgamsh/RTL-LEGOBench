module cbb_binmux #(
    parameter NUM   = 4
    ,         SEL_W = 32
    ,         PLD_W = 32
)(
     input wire [SEL_W    -1:0] sel //bin
   , input wire [NUM*PLD_W-1:0] bus    
   ,output wire [PLD_W    -1:0] pld
);

//local parameter define
localparam BIN_W = $clog2(NUM);

//signal define
wire [2**BIN_W-1:0] sel_ohot_full;
wire [NUM-1:0] sel_ohot;
assign sel_ohot = sel_ohot_full[NUM-1:0];

//main code 
bin2ohot         #(
    .BIN_W       (BIN_W         )
) u_cbb_bin2ohot (
    .bin         (sel[BIN_W-1:0])
   ,.ohot        (sel_ohot_full )
);
cbb_busmux       #(
     .NUM        (NUM           ) 
    ,.PLD_W      (PLD_W         ) 
) u_cbb_busmux   (
    .sel         (sel_ohot      ) 
   ,.bus         (bus           )    
   ,.pld         (pld           )
);

endmodule