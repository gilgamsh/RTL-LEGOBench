module cbb_arb_rr #(
    parameter REQ_NUM = 4
)(
    input wire               clk
  , input wire               rst_n
  , input wire               upd   //update grant result
  , input wire [REQ_NUM-1:0] req
  ,output wire [REQ_NUM-1:0] grt
);

//signal define
wire [REQ_NUM-1:0] rr_rpt     ;
reg  [REQ_NUM-1:0] rr_mask_tmp;
reg  [REQ_NUM-1:0] rr_mask    ;
wire [REQ_NUM-1:0] req_mask   ;
wire [REQ_NUM-1:0] grt_mask   ;
wire [REQ_NUM-1:0] grt_unmask ;
integer i;

//main code
assign rr_rpt = {grt[REQ_NUM-2:0], grt[REQ_NUM-1]};
always @(*)begin
    rr_mask_tmp[0] = rr_rpt[0];
    for(i=1;i<REQ_NUM;i=i+1)begin
        rr_mask_tmp[i] = rr_rpt[i] | rr_mask_tmp[i-1];
    end
end
always @(posedge clk or negedge rst_n)begin
    if(!rst_n)
        rr_mask <= {REQ_NUM{1'b0}};
    else if(upd)
        rr_mask <= rr_mask_tmp;
end
assign req_mask = req & rr_mask; //sequence to be queried
cbb_arb_sp        #(
    .SP_MODE      (0         ) //default low -> high
   ,.REQ_NUM      (REQ_NUM   )
) u_req_mask_sp   (
    .req          (req_mask  )
   ,.grt          (grt_mask  )
);
cbb_arb_sp        #(
    .SP_MODE      (0         ) //default low -> high
   ,.REQ_NUM      (REQ_NUM   )
) u_req_unmask_sp (
    .req          (req       )
   ,.grt          (grt_unmask)
);
assign grt = (|req_mask) ? grt_mask : grt_unmask; 

endmodule