module cbb_arbmux #(
    parameter ARB_MODE = 0
    ,         REQ_NUM  = 4
    ,         PLD_W    = 8
    ,         QOS_W    = 3
)(
     input wire                     clk
   , input wire                     rst_n
   , input wire [REQ_NUM      -1:0] vld_s
   , input wire [REQ_NUM*PLD_W-1:0] pld_s
   , input wire [REQ_NUM*QOS_W-1:0] qos_s
   ,output wire [REQ_NUM      -1:0] rdy_s
   ,output wire                     vld_m
   ,output wire [PLD_W        -1:0] pld_m
   , input wire                     rdy_m
);

//signal define
wire               upd;
wire [REQ_NUM-1:0] grt;

//main code
assign upd = |(vld_s & rdy_s);
assign rdy_s = {REQ_NUM{rdy_m}} & grt;
//arbiter inst
//ARB_SP_LSB = 0;
//ARB_SP_MSB = 1;
//ARB_RR     = 2;
//ARB_LRU    = 3;
//ARB_QRR    = 4;
cbb_arb_wrap      #(
    .ARB_MODE     (ARB_MODE) 
   ,.REQ_NUM      (REQ_NUM ) 
   ,.QOS_W        (QOS_W   ) 
) u_arb_wrap      (
    .clk          (clk     )
   ,.rst_n        (rst_n   )
   ,.upd          (upd     )
   ,.req          (vld_s   )
   ,.qos          (qos_s   )
   ,.grt          (grt     )
);
//output vld & pld
assign vld_m = |grt;
cbb_busmux        #(
    .NUM          (REQ_NUM ) 
   ,.PLD_W        (PLD_W   )
) u_busmux        (
    .sel          (grt     )
   ,.bus          (pld_s   )
   ,.pld          (pld_m   )
);

endmodule