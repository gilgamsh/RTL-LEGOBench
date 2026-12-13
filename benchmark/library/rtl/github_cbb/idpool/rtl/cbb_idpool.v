module cbb_idpool #(
    parameter ID_N = 16
    ,         ID_W = $clog2(ID_N)
)(
     input wire            clk         
   , input wire            rst_n       
   ,output wire            id_avail    
   ,input  wire            alloc_id_en 
   ,output wire [ID_W-1:0] alloc_id    
   , input wire            rls_id_en   
   , input wire [ID_W-1:0] rls_id       
);

//signal define
reg  [ID_N-1:0] id_array     ;
wire [ID_N-1:0] id_set       ;
wire [ID_N-1:0] id_clr       ;
wire [ID_N-1:0] nxt_id_array ;
wire            id_array_en  ;
wire [ID_N-1:0] alloc_id_ohot;
genvar i;
//main code
assign id_avail = ~(&id_array);
assign id_array_en = alloc_id_en || rls_id_en;
generate
    for(i=0;i<ID_N;i=i+1)begin:G_ID_MANAGE
        assign id_set[i] = alloc_id_en && (alloc_id == i);
        assign id_clr[i] =   rls_id_en && (  rls_id == i);
        assign nxt_id_array[i] = id_set[i] ? 1'b1 : id_clr[i] ? 1'b0 : id_array[i];
    end //END_G_MANAGE
endgenerate
always @(posedge clk or negedge rst_n)begin
    if(!rst_n)
        id_array <= {ID_N{1'b0}}; //id available
    else if(id_array_en)
        id_array <= nxt_id_array;
end
// arb_sp inst
cbb_arb_sp       #(
    .SP_MODE     (0             )
   ,.REQ_NUM     (ID_N          )
) u_arb_sp_lsb   (
    .req         (~id_array     )
   ,.grt         (alloc_id_ohot )
);
//ohot2bin inst
cbb_ohot2bin     #(
    .OHOT_W      (ID_N          )
) u_cbb_ohot2bin (
    .ohot        (alloc_id_ohot )
   ,.bin         (alloc_id      )
);

endmodule