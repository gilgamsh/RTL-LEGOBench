# BLOCKED: noobs_cpu_asserts

## Status

No companion pair is possible. This module has no outputs and no state; it is a
collection of simulation-only assertion helpers, not a hardware module.

## Evidence

`benchmark/library/rtl/noobs_cpu_asserts.v` (93 lines) defines four modules, each
of which has the same shape:

```verilog
module assert_never (clk, reset_, test);
    parameter msg = "assert_never_msg";
    input clk;
    input reset_;
    input test;
    always @(posedge clk) begin
        if(reset_ === 1) begin
            if(test) begin
                $display("%c[1;31m",27);
                $display("%s %m",msg);
                $display("%c[0m",27);
                $finish;
            end
        end
    end
endmodule
```

`assert_always` is identical except for the polarity of `test`; the remaining two
helpers follow the same pattern. Every port is an input.

## Why a pair cannot be written

1. **No outputs.** A companion pair's contract is the module's output behaviour
   (M_A) mirrored cycle by cycle (M_P). Here there is nothing to observe: the
   only effect is a `$display` and a `$finish`.
2. **No state to be cycle-accurate about.** The body is a combinational
   condition sampled at a clock edge; there is no register, no latency and no
   pipeline to mirror.
3. **The observable effect is process termination, not a signal.** A
   co-simulation harness cannot compare it without itself ending.
4. **It is a testbench utility, not a design unit.** The file is used by
   `noobs_cpu_idecode.v` via the `ASSERT_NEVER` macro
   (`benchmark/library/rtl/noobs_cpu_defines.vh:78`). That pair lists this file
   in its own `rtl` array, which is the only correct way for it to appear in the
   benchmark: as a dependency of a real module.

## Consequence for the audit

`benchmark/library/sc/audit.py` counts this module as unpaired. That is accurate
and should stay: the module genuinely cannot have a behavioural companion.

## Suggested handling

Treat `noobs_cpu_asserts.v` as a support file rather than a benchmark module —
either exclude it from the pairing denominator, or keep it in `rtl/` only as a
dependency of `noobs_cpu_idecode`. This is a benchmark-scope decision, not a
modelling one, so it is left to the user.
