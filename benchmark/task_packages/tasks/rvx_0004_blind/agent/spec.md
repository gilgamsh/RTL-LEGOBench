# rvx_0004_blind

Implement `rvx` with the exact parameters and ports in `top_interface.v`.
Integrate the RISC-V CPU, centralized Wishbone-compatible bus, RAM, UART,
machine timer, GPIO, and SPI. Propagate the clock/reset and configuration
parameters to their consumers, connect UART/SPI/GPIO externally, and route the
timer and UART interrupts to the CPU.

`reset` is synchronous active high and every external output must be
deterministic after reset. Preserve the memory map: RAM at `0x0000_0000`,
UART at `0x8000_0000`, timer at `0x8001_0000`, GPIO at `0x8002_0000`,
and SPI at `0x8003_0000`. `MEMORY_INIT_FILE` initializes RAM for execution.
The complete frozen benchmark library is available; do not modify library files.
