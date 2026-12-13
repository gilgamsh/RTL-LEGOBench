# edma_0008_hinted

Implement `edma` in `top_interface.v`, preserving parameters `AW` and `PW`, all power, clock, EMESH data, and register/configuration ports, and active-low reset behavior. Implement the CBB eDMA register file, descriptor fetch/control FSM, source/destination datapath, packet pass-through, 2D stride/count updates, backpressure, IRQ, and secure-region checker. Secure base/mask registers are addressed at 8/9; a nonzero mask raises security violation when source or destination masked bits differ from the base and holds the DMA controller in `DMA_ERROR` until reset. Do not modify frozen library files.

The frozen library provides the EDMA datapath, register, control, packet,
mux, and security-checker helpers. Instantiate them to build `edma`; do not
modify library files.
