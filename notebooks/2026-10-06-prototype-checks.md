# Electrical and firmware prototype checks

**Record created:** 2026-12-10  
**Event date:** 2026-10-06 (date associated with saved project discussion)  
**Record status:** Retrospective reconstruction; test environment must be confirmed  
**Basis:** Saved project discussion describing GPIO/PWM and battery-divider checks

## Objective

Check basic control-signal behavior and validate the battery-voltage sensing divider before relying on it in the integrated robot.

## Recorded observations

- Drive PWM on GPIO1 and GPIO2 was reported working at 20 kHz and 50% duty, with outputs returning to zero afterward.
- Hammer output pins GPIO38/39 (left) and GPIO40/41 (right) were reported to pass strike, return, brake, simultaneous-output, and final-safe-state checks.
- The recorded battery-divider design used R26 = 100 kΩ on the high side and an effective 50 kΩ low side (R27 || R31), for a 1:3 divider ratio.
- At an 8.4 V input, the recorded ADC result was 2.800 V; the reconstructed battery voltage was 8.401 V, an indicated difference of 0.001 V.
- An earlier calibrated-millivolt approach was reported to fail in Wokwi.

## Interpretation and limits

These results support basic signal and divider behavior in the reported test setup. The available record does not establish that these checks were performed on the final assembled hardware. Confirm whether each was simulated, bench-tested, or both, and attach the original code/output or screenshots. The 0.001 V difference is the reported calculation result, not a claim of measurement accuracy beyond the instrument and ADC calibration.

## Next steps

Repeat the divider check on the assembled PCB at multiple battery voltages and document the meter, ADC averaging/calibration, load state, and uncertainty. Verify output-safe behavior after reset and communication loss on hardware.

## Figures and attachments

- Attach divider schematic and label it Figure 1.
- Attach raw simulation or bench output and identify the environment and firmware revision.
