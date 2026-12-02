A hard-knee, fixed-threshold, high-ratio compressor built around a
current-mode VCA: an M5218L input follower, the uPC1252H2 with a 10k I/V
converter and a 1.8 n stability cap (an 8.84 kHz pole), an active treble
cut/boost stage, the 50kA LEVEL pot and a pair of class-A buffers.

The sidechain is the pedal's own: the VCA output is highpassed at 339 Hz,
full-wave rectified by a 2SC945 with a 0.7 V threshold, and used to charge the
4.7 µF timing capacitor through the 22k resistor and the 250kC ATTACK
rheostat. D6 clamps its top at the SUSTAIN voltage, and a 2SK117 buffers it
into the VCA's idling-current pin — the input that makes this VCA behave.

## Deviations

The gain law of that idling-current input is undocumented, so it is fitted;
the rectifier's transistor model, the pot tapers and the difference between the
1986 VCA and the later production part are estimates. The README lists them.
