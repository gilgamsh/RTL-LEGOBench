# helmholtz_0001

Implement `helmholtz_top_module` with the exact interface in `top_interface.v`.
Use synchronous active-high `rst` reset. `calibrate` starts calibration of all
three resonator bands; all `cal_done_flags` bits must become `3'b111`.
Process signed 16-bit audio with `base_freq`, 8-bit `q_factor`, and conditional
`mod_enable` modulation. Use fixed-point convention (`FRAC_BITS=8`, 10%
calibration tolerance), route each band from base frequency plus modulation
offset, and pass the mixed signal through the soft clipper. Keep signed
`audio_out` bounded to [-20480, 20480].

The three resonator targets use modulation offsets `mod_signal[7:0]`,
`mod_signal[9:2]`, and `mod_signal[11:4]` for low, mid, and high bands.

Reset is sampled on the rising edge. A zero target frequency is legal and must
complete calibration without division; modulation state advances only when
`mod_enable` is high.

The frozen library contains `helmholtz_resonator`, `modulator`,
`resonator_bank`, and `soft_clipper`. Directly instantiate them without
modifying library files. Provide exactly one `helmholtz_top_module` in the
candidate filelist.
