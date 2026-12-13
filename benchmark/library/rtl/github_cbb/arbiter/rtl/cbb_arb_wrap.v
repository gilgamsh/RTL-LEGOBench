module cbb_arb_wrap #(
    parameter ARB_MODE = 4
    ,         REQ_NUM  = 4
    ,         QOS_W    = 3
)(
    input wire                     clk
  , input wire                     rst_n
  , input wire                     upd   //update grant result
  , input wire [REQ_NUM      -1:0] req
  , input wire [REQ_NUM*QOS_W-1:0] qos
  ,output wire [REQ_NUM      -1:0] grt
);

//local pamameter define
localparam ARB_SP_LSB = 0;
localparam ARB_SP_MSB = 1;
localparam ARB_RR     = 2;
localparam ARB_LRU    = 3;
localparam ARB_QRR    = 4;

//main code
//arbiter inst
generate
    if(ARB_MODE==ARB_SP_LSB)begin:G_SP_LSB_INST
        cbb_arb_sp        #(
            .SP_MODE      (ARB_SP_LSB)
           ,.REQ_NUM      (REQ_NUM   )
        ) u_arb_sp_lsb    (
            .req          (req       )
           ,.grt          (grt       )
        );
    end //END_G_SP_LSB_INST
    else if(ARB_MODE==ARB_SP_MSB)begin:G_SP_MSB_INST
        cbb_arb_sp        #(
            .SP_MODE      (ARB_SP_MSB)
           ,.REQ_NUM      (REQ_NUM   )
        ) u_arb_sp_msb    (
            .req          (req       )
           ,.grt          (grt       )
        );
    end //END_G_SP_MSB_INST
    else if(ARB_MODE==ARB_RR)begin:G_RR_INST
        cbb_arb_rr        #(
            .REQ_NUM      (REQ_NUM   )
        ) u_arb_rr        (
            .clk          (clk       )
           ,.rst_n        (rst_n     )
           ,.upd          (upd       )
           ,.req          (req       )
           ,.grt          (grt       )
        );
    end //END_G_RR_INST
    else if(ARB_MODE==ARB_LRU)begin:G_LRU_INST
        cbb_arb_lru       #(
            .REQ_NUM      (REQ_NUM   )
        ) u_arb_lru       (
            .clk          (clk       )
           ,.rst_n        (rst_n     )
           ,.upd          (upd       )
           ,.req          (req       )
           ,.grt          (grt       )
        );
    end //END_G_LRU_INST
    else if(ARB_MODE==ARB_QRR)begin:G_QRR_INST
        cbb_arb_qrr       #(
            .REQ_NUM      (REQ_NUM   )
           ,.QOS_W        (QOS_W     )
        ) u_arb_qrr       (
            .clk          (clk       )
           ,.rst_n        (rst_n     )
           ,.upd          (upd       )
           ,.req          (req       )
           ,.qos          (qos       )
           ,.grt          (grt       )
        );
    end //END_G_QRR_INST
endgenerate

endmodule 