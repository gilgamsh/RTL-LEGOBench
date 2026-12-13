# noobs_cpu_0002_blind

Implement `noobs_cpu` in `rtl/noobs_cpu.sv` with the exact interface in `top_interface.v`.
The synchronous `reset_` input is low during reset and high for operation. Fetch bytes from `i_data` at `i_addr`; implement the four-stage 8-bit instruction pipeline (fetch, decode, four-register file, execute) and drive the data-memory handshake on `m_en`, `m_rd`, `m_wr`, `m_addr`, and `m_*_data`. Keep the architectural registers and status state reset to zero. A `0x00` instruction is NOP and `0x02` halts execution; halt is observable through the `u_idecode.halted` hierarchy used by the evaluator. Do not modify frozen library files.

The complete frozen benchmark library is available for reuse. Preserve the
specified instruction and memory-bus behavior.
