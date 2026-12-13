# digital_stopwatch_0001_hinted

Implement `dig_stopwatch_top` in `top_interface.v`.

`CLK_FREQ` is the number of input-clock cycles per stopwatch second and
defaults to 50,000,000. `reset` is active-high asynchronous reset. While
`start_stop` is high, a divider emits a one-cycle tick every `CLK_FREQ` clock
cycles; while low, timing and displayed values pause. The outputs count
seconds 0–59 and minutes 0–59. `hour` asserts when minutes roll from 59 to 0.
`second_pulse`, `minute_pulse`, and `hour_pulse` indicate the corresponding
rollover. `beep` asserts on an hour rollover and clears on the following
second tick (it is held between those ticks). At 59:59 with `hour` already set,
the counters saturate and no further pulses or beep are generated.

The library provides the reusable `dig_stopwatch` counter core. Instantiate it
behind your pauseable `CLK_FREQ` divider. Do not modify the supplied library.
