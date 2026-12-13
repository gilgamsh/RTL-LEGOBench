module cbb_arb_sp #(
    parameter SP_MODE = 0 //0:low -> high; 1:high -> low
    ,         REQ_NUM = 4
)(    
     input wire [REQ_NUM-1:0] req
   ,output wire [REQ_NUM-1:0] grt
);

//main code
generate
    if(SP_MODE==0)begin:G_LSB_ARB
        assign grt = req & (~req + 1'b1);
    end //END_G_LSB_ARB
    else begin:G_MSB_ARB
        genvar i;
        wire [REQ_NUM-1:0] req_reorder;
        wire [REQ_NUM-1:0] grt_reorder;
        assign grt_reorder = req_reorder & (~req_reorder + 1'b1);
        for(i=0;i<REQ_NUM;i=i+1)begin:G_REORDER
            assign req_reorder[i] = req[REQ_NUM-1-i];
            assign grt[i] = grt_reorder[REQ_NUM-1-i]; 
        end //END_G_REORDER
    end //END_G_MSB_ARB
endgenerate

endmodule