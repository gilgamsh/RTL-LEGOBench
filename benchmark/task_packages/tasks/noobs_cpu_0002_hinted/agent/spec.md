# noobs_cpu_0002_hinted

Implement `noobs_cpu` in `rtl/noobs_cpu.sv` with the exact interface in `top_interface.v`. The synchronous `reset_` input is low during reset and high for operation. Fetch bytes from `i_data` at `i_addr`; implement the four-stage 8-bit instruction pipeline (fetch, decode, four-register file, execute) and drive the data-memory handshake on `m_en`, `m_rd`, `m_wr`, `m_addr`, and `m_*_data`. Keep the architectural registers and status state reset to zero. A `0x00` instruction is NOP and `0x02` halts execution; halt is observable through the `u_idecode.halted` hierarchy used by the evaluator. Do not modify frozen library files.

The supplied heavy repository is task-specific source context and is not part
of the shared library. The frozen library provides `ifetch`, `idecode`,
`reg_file`, `execute`, the assertion modules, and `noobs_cpu_defines.vh`.
Directly instantiate the four pipeline modules with instance names `u_ifetch`,
`u_idecode`, `u_reg_file`, and `u_execute`; do not modify library files.
