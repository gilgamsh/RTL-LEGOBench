# jpeg_runlength_enc_0001

Implement `jpeg_runlength_enc` using the exact interface in `top_interface.v`.
Inputs are serialized signed 12-bit DCT coefficients. `dstrb_in` marks the DC
coefficient of a new 64-coefficient block. Emit `(run,size,amplitude)` events:
the DC event has run zero and `bstart_out=1`; a nonzero AC event carries the
number of preceding zeros; every sixteen AC zeros emits ZRL `(15,0,0)`; a
partial zero run at coefficient 63 emits EOB `(0,0,0)`. Size is the bit length
of the coefficient magnitude and amplitude preserves the signed input value.

`reset_in` is synchronous active high. The pipeline is stage1 plus four
registered RZS stages, so an accepted event appears on the fifth rising edge
including input capture. `enable_in=0` freezes every stage and accepts no
coefficient.

The complete frozen benchmark library is available. Relevant reusable modules
are `jpeg_runlength_stage1` and `jpeg_runlength_rzs`; instantiate or copy
them without modifying frozen files.
