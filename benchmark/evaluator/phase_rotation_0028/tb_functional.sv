`timescale 1ns/1ps
module tb;
  parameter integer NS=32, NBW_DATA_IN=8, NBI_DATA_IN=NBW_DATA_IN-2, NS_PROC=23, NBW_PILOT_POS=5, NBW_TH_PROC=NBW_DATA_IN+2;
  localparam logic [22:0] HI=23'b10101010111011101000000,HQ=23'b11011001100011010001110;
  logic clk=0,rst_async_n=1,i_valid=0,i_enable=0,i_proc_pol=0; logic [NBW_PILOT_POS-1:0] i_proc_pos=0; logic [NBW_TH_PROC-1:0] i_static_threshold=0; logic [NBW_DATA_IN*(NS+NS_PROC-1)-1:0] i_data_i=0,i_data_q=0; logic o_proc_detected;
  logic golden_detected; logic [NBW_TH_PROC-1:0] captured_threshold,energy_h,energy_v,window_energy; integer cycle,k;
  always #5 clk=~clk;
  detect_sequence #(.NS(NS),.NBW_PILOT_POS(NBW_PILOT_POS),.NBW_DATA_IN(NBW_DATA_IN),.NBI_DATA_IN(NBI_DATA_IN),.NBW_TH_PROC(NBW_TH_PROC),.NBW_ENERGY(NBW_TH_PROC),.NS_PROC(NS_PROC),.NS_PROC_OVERLAP(NS_PROC-1)) dut(.clk(clk),.rst_async_n(rst_async_n),.i_valid(i_valid),.i_enable(i_enable),.i_proc_pol(i_proc_pol),.i_proc_pos(i_proc_pos),.i_static_threshold(i_static_threshold),.i_data_i(i_data_i),.i_data_q(i_data_q),.o_proc_detected(o_proc_detected));
  detect_sequence_golden #(.NS(NS),.NBW_PILOT_POS(NBW_PILOT_POS),.NBW_DATA_IN(NBW_DATA_IN),.NBI_DATA_IN(NBI_DATA_IN),.NBW_TH_PROC(NBW_TH_PROC),.NBW_ENERGY(NBW_TH_PROC),.NS_PROC(NS_PROC),.NS_PROC_OVERLAP(NS_PROC-1)) golden(.clk(clk),.rst_async_n(rst_async_n),.i_valid(i_valid),.i_enable(i_enable),.i_proc_pol(i_proc_pol),.i_proc_pos(i_proc_pos),.i_static_threshold(i_static_threshold),.i_data_i(i_data_i),.i_data_q(i_data_q),.o_proc_detected(golden_detected));
  task compare; begin #1;if(o_proc_detected!==golden_detected)$fatal(1,"cycle %0d detection %b/%b pol=%b pos=%0d threshold=%0d",cycle,o_proc_detected,golden_detected,i_proc_pol,i_proc_pos,i_static_threshold);end endtask
  task tick; begin @(posedge clk);cycle=cycle+1;compare;end endtask
  initial begin
    cycle=0;#1 rst_async_n=0;#1;if(o_proc_detected!==0)$fatal(1,"async reset failed");repeat(2)tick;
    @(negedge clk);rst_async_n=1;i_enable=1;i_valid=1;i_proc_pos=0;i_static_threshold=0;
    for(k=0;k<NS_PROC;k=k+1)begin
      case({HI[k],HQ[k]})
        2'b00:begin i_data_i[k*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;i_data_q[k*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);end
        2'b01:begin i_data_i[k*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;i_data_q[k*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;end
        2'b10:begin i_data_i[k*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);i_data_q[k*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);end
        2'b11:begin i_data_i[k*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);i_data_q[k*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;end
      endcase
    end
    tick;@(negedge clk);i_valid=0;repeat(5)tick;
    captured_threshold=golden.energy;
    @(negedge clk);i_valid=1;i_proc_pol=0;i_proc_pos=0;i_static_threshold=captured_threshold;
    tick;@(negedge clk);i_valid=0;repeat(5)tick;

    // Measure H/V energies and choose a threshold strictly between them.
    @(negedge clk);i_valid=1;i_proc_pol=0;i_proc_pos=0;i_static_threshold={NBW_TH_PROC{1'b1}};
    tick;@(negedge clk);i_valid=0;repeat(5)tick;energy_h=golden.energy;
    @(negedge clk);i_valid=1;i_proc_pol=1;i_proc_pos=0;
    tick;@(negedge clk);i_valid=0;repeat(5)tick;energy_v=golden.energy;
    if(energy_h==energy_v)$fatal(1,"polarity test vector has equal energies");
    @(negedge clk);i_valid=1;i_proc_pol=(energy_v>energy_h);i_proc_pos=0;
    i_static_threshold=(energy_h<energy_v)?energy_h+1'b1:energy_v+1'b1;
    tick;@(negedge clk);i_valid=0;repeat(5)tick;

    // Isolate the final legal window; a design that ignores i_proc_pos sees zeros.
    @(negedge clk);i_valid=1;i_proc_pol=0;i_proc_pos=NS-1;i_static_threshold={NBW_TH_PROC{1'b1}};
    i_data_i='0;i_data_q='0;
    for(k=0;k<NS_PROC;k=k+1)begin
      case({HI[k],HQ[k]})
        2'b00:begin i_data_i[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;i_data_q[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);end
        2'b01:begin i_data_i[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;i_data_q[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;end
        2'b10:begin i_data_i[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);i_data_q[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);end
        2'b11:begin i_data_i[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=-((1<<(NBW_DATA_IN-1))-1);i_data_q[(NS-1+k)*NBW_DATA_IN +: NBW_DATA_IN]=(1<<(NBW_DATA_IN-1))-1;end
      endcase
    end
    tick;@(negedge clk);i_valid=0;repeat(5)tick;window_energy=golden.energy;
    if(window_energy==0)$fatal(1,"window test vector has zero energy");
    @(negedge clk);i_valid=1;i_static_threshold=window_energy;
    tick;@(negedge clk);i_valid=0;repeat(5)tick;
    @(negedge clk);i_valid=1;i_enable=0;i_static_threshold=0;tick;@(negedge clk);i_valid=0;i_enable=1;repeat(5)tick;
    @(negedge clk);#2 rst_async_n=0;#1;if(o_proc_detected!==0)$fatal(1,"mid-cycle reset failed");
    $display("phase_rotation_0028 functional PASS");$finish;
  end
endmodule
