module cbb_arb_qrr #(
    parameter REQ_NUM  = 4
    ,         QOS_W    = 3
)(
    input wire                     clk
  , input wire                     rst_n
  , input wire                     upd   //update grant result
  , input wire [REQ_NUM      -1:0] req
  , input wire [REQ_NUM*QOS_W-1:0] qos
  ,output wire [REQ_NUM      -1:0] grt
);

//local parameter define
localparam QOS_NUM = 2**QOS_W;

//signal define
genvar i, j;
wire [QOS_NUM*REQ_NUM-1:0] qos_array    ;
wire [QOS_NUM-1:0]         qos_array_req;
wire [QOS_NUM-1:0]         qos_array_grt;
wire [REQ_NUM-1:0]         rr_req       ;

//main code
generate
    for(i=0;i<QOS_NUM;i=i+1)begin:G_QOS_LOOP
        for(j=0;j<REQ_NUM;j=j+1)begin:G_REQ_LOOP
            assign qos_array[i*REQ_NUM+j] = req[j] && (qos[j*QOS_W +: QOS_W] == i);
        end
        assign qos_array_req[i] = |qos_array[i*REQ_NUM +: REQ_NUM];
    end
endgenerate
//select the max qos level
cbb_arb_sp     #(
    .SP_MODE   (1            ) //high -> low
   ,.REQ_NUM   (QOS_NUM      )
) u_sp_qos_max (
    .req       (qos_array_req)
   ,.grt       (qos_array_grt) //ohot
);

cbb_busmux     #(
    .NUM       (QOS_NUM      )
   ,.PLD_W     (REQ_NUM      )
) u_busmux     (
    .sel       (qos_array_grt)
   ,.bus       (qos_array    )
   ,.pld       (rr_req       )
);

cbb_arb_rr     #(
    .REQ_NUM   (REQ_NUM      )
) u_arb_rr     (
    .clk       (clk          )
   ,.rst_n     (rst_n        )
   ,.upd       (upd          )
   ,.req       (rr_req       )
   ,.grt       (grt          )
);

endmodule