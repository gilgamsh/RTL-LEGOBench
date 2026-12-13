// SPDX-License-Identifier: MIT
// Copyright (c) 2026 HiComposerBench Authors
// Icarus-compatible subset of TinyCBB's Questa regression manager API.

`ifndef FILE_SIM_GLB_SV
`define FILE_SIM_GLB_SV

class RGRS_MNG;
    integer chk_num_max;
    integer chk_num_cur;
    string tc_name;

    function new(string name, integer maximum);
        tc_name = name;
        chk_num_max = maximum;
        chk_num_cur = 0;
    endfunction

    function void one_chk_done(string message);
        chk_num_cur = chk_num_cur + 1;
        $display("check %0d/%0d: %s", chk_num_cur, chk_num_max, message);
        if (chk_num_cur >= chk_num_max) begin
            $display("PASS: %s", tc_name);
            $finish;
        end
    endfunction

    task wait_chks_done(time runtime_max);
        #runtime_max;
        $fatal(1, "%s timed out at %0d/%0d checks", tc_name, chk_num_cur, chk_num_max);
    endtask
endclass

`endif
