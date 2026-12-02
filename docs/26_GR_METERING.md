# Gain-reduction metering update

The previous GUI needle displayed the BAL A / ZERO / BAL B plate-current approximation. Its default ZERO selection measures the differential between the two modeled banks and can remain near zero while the compressor is reducing gain. It was not a gain-reduction meter.

The processor now publishes the active `LimiterChannel::grDbNow()` value for left and right through lock-free atomics once per audio block. The GUI displays a 0–20 dB gain-reduction scale, with 0 dB at the right stop and increasing reduction moving the needle left. A numeric `GR x.x dB` readout is shown on each meter.

The threshold regression test uses a 96 kHz, +15 dBm-equivalent 1 kHz sine, input gain step 13 and time constant 3. Expected software-model readings are approximately 0.00 dB at threshold 0, 4.58 dB at threshold 5 and 9.45 dB at threshold 10.

These are readings from the current gain-law model, not hardware-calibrated Fairchild 670 meter-transfer measurements. The 0–20 dB scale is a practical display range. FL Studio and Cubase host verification remains required.