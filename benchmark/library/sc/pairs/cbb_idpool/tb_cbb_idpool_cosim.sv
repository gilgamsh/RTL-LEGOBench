// SPDX-License-Identifier: MIT
`timescale 1ns/1ps
module tb;reg clk=0;
reg [0:0] rst_n;
reg [0:0] alloc_id_en;
reg [0:0] rls_id_en;
reg [1:0] rls_id;
wire [0:0] id_avail;reg [0:0] e_id_avail;
wire [1:0] alloc_id;reg [1:0] e_alloc_id;
cbb_idpool #(.ID_N(4),.ID_W(2)) dut(.clk(clk),.rst_n(rst_n),.alloc_id_en(alloc_id_en),.rls_id_en(rls_id_en),.rls_id(rls_id),.id_avail(id_avail),.alloc_id(alloc_id));integer sf,ef,r,i;reg[4095:0] path,hdr;initial begin if(!$value$plusargs("STIM=%s",path))$fatal(1);sf=$fopen(path,"r");if(!$value$plusargs("EXP=%s",path))$fatal(1);ef=$fopen(path,"r");if(!sf||!ef)$fatal(1);r=$fgets(hdr,sf);r=$fgets(hdr,ef);for(i=0;i<512;i=i+1)begin clk=0;r=$fscanf(sf,"%h %h %h %h\n",rst_n,alloc_id_en,rls_id_en,rls_id);if(r!=4)$fatal(1);#2;clk=1;#2;r=$fscanf(ef,"%h %h\n",e_id_avail,e_alloc_id);if(r!=2)$fatal(1);if(id_avail!==e_id_avail)$fatal(1,"cbb_idpool cycle %0d id_avail %h != %h",i,id_avail,e_id_avail);if(alloc_id!==e_alloc_id)$fatal(1,"cbb_idpool cycle %0d alloc_id %h != %h",i,alloc_id,e_alloc_id);end $display("COSIM PASS cbb_idpool 512 cycles");$finish;end endmodule
