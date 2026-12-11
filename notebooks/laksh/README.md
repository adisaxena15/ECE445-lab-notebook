# Lab Notebook: Laksh Sharma

ECE 445, Fall 2026, Team 51: **Dual Smash** (with Aditya Saxena)

- Entries are in date order. Each has the **date**, the **objectives** for that session, and a **record** of what was done, measured and decided.
- Figures are in [`images/`](images/). Equations are numbered (Eq. 1), (Eq. 2), … and references are at the end.
- The hands-on work in this notebook runs from Nov 30 to Dec 10, 2026. The lab was closed during fall break and the week before it, so the board rebuild started on Nov 30.
- Aditya's notebook is in [`../aditya/`](../aditya/). The PCB files are in [`board/`](../../board/) and the final firmware is in [`firmware/`](../../firmware/).

## Contents

| Date | Entry |
|---|---|
| Nov 30–Dec 1 | [1. Fresh board: paste, bake and initial checks](#1-nov-30-to-dec-1-2026-fresh-board-paste-bake-and-initial-checks) |
| Dec 1 | [2. I2C debug and through-hole soldering](#2-dec-1-2026-i2c-debug-and-through-hole-soldering) |
| Dec 2–3 | [3. U2 regulator re-test and replacement choice](#3-dec-2-to-3-2026-u2-regulator-re-test-and-replacement-choice) |
| Dec 3 | [4. DFR0379 regulator setup and R&V test](#4-dec-3-2026-dfr0379-regulator-setup-and-rv-test) |
| Dec 3 | [5. Cables, fuse, battery harness, first battery power-up](#5-dec-3-2026-cables-fuse-battery-harness-first-battery-power-up) |
| Dec 4 | [6. Power connection: ESP32 damaged](#6-dec-4-2026-power-connection-esp32-damaged) |
| Dec 4 | [7. Failure analysis and recovery plan](#7-dec-4-2026-failure-analysis-and-recovery-plan) |
| Dec 4 | [8. CAD V2 and V2 fast](#8-dec-4-2026-cad-v2-and-v2-fast) |
| Dec 5 | [9. Replacement ESP32-S3 module soldered](#9-dec-5-2026-replacement-esp32-s3-module-soldered) |
| Dec 7, 12:30–1:45 am | [10. New ESP32 bring-up and proof captures](#10-dec-7-2026-1230-to-145-am-new-esp32-bring-up-and-proof-captures) |
| Dec 7 | [11. CAD fixes](#11-dec-7-2026-cad-fixes) |
| Dec 7, evening | [12. PCB in the chassis: nothing moves (J9 open)](#12-dec-7-2026-evening-pcb-in-the-chassis-nothing-moves-j9-open) |
| Dec 8, ~1–5 am | [13. Resets after arming](#13-dec-8-2026-1-to-5-am-resets-after-arming) |
| Dec 8, ~11 am–noon | [14. Impact sensor and audio tuning; presentation feedback](#14-dec-8-2026-11-am-to-noon-impact-sensor-and-audio-tuning-presentation-feedback) |
| Dec 9 | [15. Final verification and final report](#15-dec-9-2026-final-verification-and-final-report) |
| Dec 10 | [16. Final firmware, design changes and lessons](#16-dec-10-2026-final-firmware-design-changes-and-lessons) |
| — | [References](#references) |

---

## 1. Nov 30 to Dec 1, 2026: Fresh board, paste, bake and initial checks

**Objectives**
- Assemble a fresh board, skipping U2, and continue with the through-hole components and initial checks.

**Record**
- We taped the board in place, applied solder paste and secured the stencil. Aditya helped tape and position the board and stencil; I handled attaching the components.
- The paste application initially looked successful. We left the board overnight, and the solder paste dried, so we returned on Dec 1 and restarted the soldering process.
- I followed the KiCad file when placing the SMD parts, skipping U2, the test points and the through-holes. I soldered the fine-pitch ICs first, followed by the smaller components and the ESP32.
- After soldering, USB-C was not detected because the J1 CC pins were not soldered. I reflowed them, and the ESP32 enumerated over USB.
- EN initially read 0 V at C3/R1. I found the probe was on flux residue; after cleaning with IPA, EN read 3.3 V.
- Since U2 was not populated, we supplied 3.3 V from the bench through TP2/TP4.
- On Dec 1, the I2C scan initially found nothing at `0x20`. I swapped U4 for the spare, but that did not fix it. I tested SDA and SCL separately and found that GPIO9/SCL was not soldered correctly. After reflowing the pad, the MCP23017 appeared at `0x20`.
- I also checked the other critical ESP32 signals, including the hammer drivers, drive PWM, audio, camera clock and motor cutoff. I soldered the through-hole connectors and left J2 out because of the reversed footprint.

**End of session**
- We had restarted the soldering after the paste dried, restored the MCP23017’s I2C connection and completed most of the through-hole soldering.

---

## 2. Dec 1, 2026: I2C debug and through-hole soldering

**Objectives**
- Get the MCP23017 I/O expander (U4, I2C 0x20) answering.
- Solder all through-hole connectors.

**Record**
- The I2C scan found nothing at 0x20. We swapped U4 for the spare, with no change.
- Toggle test: a sketch driving GPIO8 (SDA) and GPIO9 (SCL) high/low every 5 s while I probed U4 pin 13 (SDA) and pin 12 (SCL) against ground. SDA switched; SCL did not.
- Root cause: **ESP32 pad 17 (GPIO9/SCL) was not soldered.** The layout has vias in or at the edge of many ESP32 pads, and solder drains into them during reflow. Reflowed pad 17, and the scan found 0x20.
- Pads with this risk (for any future rework): 2, 4, 13, 14, 17, 21, 22, 23, 24, 31–34, 35, 39.
- Ran the same toggle method on the other critical ESP32 signals (hammer drivers, drive PWM, audio, camera clock, motor cutoff). All passed.
- Lesson: toggle one signal at a time and probe its destination.
- Through-hole order: J18 (UART header), J19 (camera socket), J5–J8 (ToF), 2-pin JSTs (J3/J4, J10–J17), F1 fuse holder and J9 (higher iron temperature for the big copper). J2 left out because of the reversed footprint.
- Wiring spec written for the team: 18 AWG silicone for the battery/power path, 22–26 AWG for the JST XH cables, 22 AWG for the regulator leads. ToF cables wired by the module's printed labels, not pin order, because the TOF400C pin order differs from J5–J8.

---

## 3. Dec 2 to 3, 2026: U2 regulator re-test and replacement choice

**Objectives**
- Check whether an old AP63203 still works before buying a replacement.

**Record**
- Loose-chip meter checks passed. I then soldered it on a stripped old board with new C4, C5, C6 and L1.
- Mistake caught: C4 (electrolytic) went in reversed. Fixed by beep test: the − leg goes to the pad that beeps to TP4. Lesson: place polarized caps by beep test, not by "top/bottom" descriptions.
- On that board TP2 ↔ TP4 read ≈ 3 Ω, with no visible bridge.
- Power test, 7.4 V / 1 A limit: TP2 = **0.3 V**. U2 is not usable.
- Replacement choice: a buck module, not an LDO. The 3.3 V rail requirement goes up to 1 A, and an LDO would burn:

```
P_LDO = (V_in − V_out) × I = (8.4 − 3.3) × 1.0 = 5.1 W                       (Eq. 1)
```

That is far too much heat for a small part inside the robot.
- Bought 2× **DFRobot DFR0379** (LM2596 buck, 4–40 V in, adjustable out, 3 A max, reverse-polarity protection) from the ECE Supply Center, stock # 90133000, $4.41 each [7].

---

## 4. Dec 3, 2026: DFR0379 regulator setup and R&V test

**Objectives**
- Set the module to 3.30 V and run the Power R&V test for the 3.3 V rail before connecting it to the PCB.

**Record**
- Set-up: E3631A bench supply into IN+/IN−, Keysight 34461A (DCV) on OUT+/OUT− [8]. Trimmed to **3.298 V** on the 34461A (the module's own display read ~3.2 V, so I trust the 34461A). Trimpot locked with hot glue.
- No electronic load was available, so I built one from 13 Ω 1 W resistors:

```
Bundle A:     2 × 13 Ω in parallel = 6.5 Ω   → I = 3.3 / 6.5  = 0.51 A
Bundle A + B: 4 × 13 Ω in parallel = 3.25 Ω  → I = 3.3 / 3.25 = 1.02 A
Power per resistor: P = V² / R = 3.3² / 13 = 0.84 W  (under the 1 W rating)   (Eq. 2)
```

```
Test set-up
  E3631A (+25V or +6V channel) ──► DFR0379 IN+/IN−
  DFR0379 OUT+/OUT− ──► 34461A (DCV)  and  ──► load bundle (0 / 0.5 / 1.0 A)
```

- Problem found: at 6.0 V in / 1 A out, the E3631A +25V channel hit its **1 A current limit** (CC at 0.999 A) and the output sagged to ≈ 3.1 V. That reading is invalid (supply-limited), not a regulator failure. Redone on the **+6V channel** (up to 5 A), which passed.
- Results, output voltage (bench input current in brackets):

| Input | 0 A | ≈ 0.5 A | ≈ 1.0 A |
|---|---|---|---|
| 6.0 V | 3.30 V (0.020 A) | 3.30 V (0.385 A) | 3.30 V (0.77 A, +6V channel) |
| 7.4 V | 3.30 V (0.019 A) | 3.29 V (0.315 A) | 3.29 V (0.630 A) |
| 8.4 V | 3.30 V (0.020 A) | 3.29 V (0.275 A) | 3.28 V (0.544 A) |

- **All 9 readings are within 3.135–3.465 V: PASS.** Worst case 3.28 V (−0.6%). Load regulation ≈ 0.6%, line regulation ≈ 0%.
- Efficiency:

```
η = (V_out × I_out) / (V_in × I_in)
e.g. 7.4 V, 1 A:  (3.29 × 3.29/3.25) / (7.4 × 0.630) = 3.33 / 4.66 = 71.4 %    (Eq. 3)
```

≈ 72% at every input, typical for an LM2596 at a low output voltage [3]. No-load input power 0.12–0.17 W.

---

## 5. Dec 3, 2026: Cables, fuse, battery harness, first battery power-up

**Objectives**
- Make all motor and sensor cables, get the fuse, build the battery harness, and run the board from the battery for the first time.

**Record**
- **Cables:** soldered wires to the N20 motor tabs and crimped JST XH terminals. We had no JST crimp tool, so I used needle-nose pliers plus a small amount of solder on the wire-gripping wings only, keeping the pin box and locking tab free of solder. Each crimp checked with a pull test, a continuity test while wiggling the wire, and a housing fit test.
- **Fuse:** bought a Bussmann ATM 7.5 A mini blade fuse at AutoZone (matched against look-alikes by the packaging). Checked that F1 conducts from TP1 to the J2 + pad.
- **Regulator wired to the board:** IN+ → TP1 (VBAT after the fuse), OUT+ → TP2 (3.3 V rail), IN− and OUT− → TP4. This puts the module where U2 was: TP1 is the same copper as U2's IN/EN pins, TP2 the same copper U2 fed through L1. L1 and C5 only connect to U2's switching pins and are now unused.
- **Battery harness:** battery XT30 + → red → FingerTech kill switch → red → J2 hole printed "−" (really +). Battery − → black → J2 hole printed "+" (really ground). Checked by beep test before soldering. The kill switch is on the main lead, so it turns off everything, not just the motors.

```
Power path (after this entry)
  Battery + ─ XT30 ─ kill switch ─ J2 (+) ─ F1 7.5 A ─ VBAT/TP1 ─┬─ DFR0379 IN+ → OUT+ → TP2 (3.3 V)
                                                               └─ J9 ─ Q1 ─ MOTOR_PWR (drivers)
  Battery − ─ XT30 ─ J2 (GND) ─ ground plane;  DFR0379 IN−/OUT− → TP4
```

- **First battery power-up:** kill switch on, the module display showed ≈ 7.5 V input, the ESP32 booted and its WiFi network appeared.
- **Firmware review (same evening):** checked the firmware against the PCB netlist and fixed 12 bugs, including: battery divider ratio wrong (read 4% high; the board divides by 3.0), the camera driver opening a second I2C port on the MCP23017's pins, USB serial prints that could block the control loop for ~2 s, and a failsafe that only ran inside `loop()`. A new 10 ms safety timer now cuts GPIO47 (motor power) after 300 ms without packets or a stalled loop; the watchdog went from 5 s to 1.5 s. Simulation tests on a PC (34 scenarios) passed. Pushed to the team repo as branch `firmware-safety-pass`.

---

## 6. Dec 4, 2026: Power connection, ESP32 damaged

**Objectives**
- Connect the power subsystem and check the board’s power path.

**Record**
- While connecting the power subsystem, we used the multimeter’s continuity mode on a powered circuit and used TP4 as the true ground, even though its ground path was not suitable for that role.
- The board smoked and shut off. We disconnected power and stopped to inspect the board.
- After power was removed, I checked the fuse and ground connections. The fuse still conducted, but TP4 did not have a reliable connection to the board’s true ground.
- I checked the ESP32 with a bench-supplied 3.3 V rail. Its 3V3 and EN pins had voltage, but it stayed cold, did not enumerate over USB, and did not start Wi-Fi. We concluded that the ESP32 was damaged.

**End of session**
- We paused integration. The ESP32 needed to be resoldered before we could continue testing.

---

## 7. Dec 4, 2026: Failure analysis and recovery plan

**Objectives**
- Understand the failure well enough to explain it and prevent it.
- Get the robot running again.

**Record: first actions (early morning)**
- Moved the regulator ground (IN− and OUT−) from TP4 to the **J2 ground hole**, which is the battery's negative itself.
- Covered TP1, TP2, TP4 and the damaged strip with glue. New rules: never probe TP1–TP6 live; meter ground only on the J2 ground hole or J18 pin 2; clip the meter on with power off; feed the bench supply by twisting its wires into the buck module's screw terminals.
- Fallback attempt: an ESP32 DevKit V1 wired to the board with jumpers (with a firmware port: pin changes, no camera). Blocked because we had no micro-USB data cable, then dropped when a new ESP32-S3 module arrived.
- Emailed Prof. Gruev about the damage (~3:56 am). Printed the demo packet (high-level requirements, block diagram, all R&V tables), the regulator R&V results and a build log.
- C3 (1 µF EN capacitor, heated during rework): read ≈ 0.1 nF on the 34461A capacitance range and overload on resistance, so it is open, not shorted. Left it off; R1 still pulls EN up.

**Record: root-cause analysis (afternoon, after our TA questioned the first explanation)**
- The meter did not cause the short. On DCV it is 10 MΩ, and the leads were in the HI/LO jacks, not the current jacks. Something physical bridged battery + (TP1) to TP4: the probe tip slipping, or a strand from the wires soldered on the pads. The pads are only 2.1 mm apart. We cannot prove which.
- From the board file (Fig. 1): TP4, C4, C11, C6, C7, U2's ground pin and the battery divider form a top-copper ground island with **no vias** to the bottom ground plane. TP4's only path to ground is **one 0.5 mm trace, about 43 mm long**, passing 0.56 mm from TP1 and 0.2 mm from TP2.
- The burn marks on the board follow exactly that route. My first note said the burned trace was the 3.3 V trace; that was **wrong**. The 3.3 V trace to J6 runs right beside it, but the burned one is the ground trace.

![Fig. 1: TP4 ground route](images/fig01_tp4_ground_route.png)
*Fig. 1: Top-layer copper near TP4, drawn from the KiCad board file. Red = the only ground path from TP4 (0.5 mm, ≈ 43 mm), blue = 3.3 V, orange = VBAT.*

- Short path and current. Trace resistance (1 oz copper, 35 µm thick, ρ = 1.72 × 10⁻⁸ Ω·m):

```
R_trace = ρ L / (w t) = 1.72e-8 × 0.043 / (0.5e-3 × 35e-6) ≈ 42 mΩ              (Eq. 4)
I_short ≈ V_batt / R_loop ≈ 8 V / (0.09 – 0.12 Ω) ≈ 70 – 90 A                     (Eq. 5)
```

(R_loop = battery, wires, kill switch, fuse 10.85 mΩ [4], two parallel 0.5 mm traces into TP1, and the single 43 mm ground trace.)
- Why the trace failed before the fuse. Onderdonk's adiabatic fusing equation [5], with A in circular mils (0.5 mm × 35 µm ≈ 34.5 cmil), T_m = 1083 °C, T_a = 25 °C:

```
I²t (melt) = A² × log10(1 + (T_m − T_a)/(234 + T_a)) / 33
           = 34.5² × 0.706 / 33 ≈ 25 A²s                                            (Eq. 6)
Littelfuse MINI 7.5 A fuse, typical melting I²t ≈ 68 A²s [4]
```

The single ground trace carries all the current and needs only about a third of the fuse's energy, so it opened in a few milliseconds while the fuse survived. The TP1 side splits the current over two parallel traces (each gets ¼ of the heating), and J2 → F1 is 1.5–3 mm wide.
- Why the ESP32 died: the regulator's ground was on TP4. During the short, TP4 rose above true ground, and once the trace opened with TP4 still bridged to TP1 it sat near battery voltage. The module's output is 3.3 V above its own ground, and its catch diode conducts from its ground to its output, so:

```
V_TP4 ≈ I × R_trace ≈ 80 A × 0.042 Ω ≈ 3.4 V   (first millisecond)
V_3V3 ≈ V_TP4 + 3.3 V ≈ 6.7 V, rising to ≈ 8 V once the trace opened             (Eq. 7)
ESP32-S3 absolute maximum supply: 3.6 V [2]
```

The board shut off because the module's IN+ and IN− were both at battery + (no input voltage).
- Design flaw to own: the regulator corner's ground has no vias to the ground plane and relies on one long thin trace next to the battery pad. For a respin: ground vias at TP4 and at every regulator capacitor, wider traces, more spacing from TP1.
- Side effect found from the same file: the battery divider's ground (R27, R31, C23) also only connects through TP4. With TP4 cut off, GPIO5 would see the battery through R26 (100 kΩ). Must be fixed before powering a new ESP32 (done in entry 9).
- New ESP32-S3-WROOM-1 module obtained to replace the dead one.

---

## 8. Dec 4, 2026: CAD V2 and V2 fast

**Objectives**
- Turn the v1 drive base into a full robot: chassis, enclosure, hammer pods, caster, regulator and sensor mounts.

**Record**
- Built V2 in CadQuery from the v1 script, the KiCad PCB file and the design document. Decisions:
  - Regulator module on the **right** wall in a removable bracket (the left wall clashes with the J9 plug).
  - Battery at the rear, sliding out through a door (under the PCB it could not be removed).
  - Hammer pods at the front corners per the design doc: arm HOME = folded back along the outside of the side wall, STRIKE = 90° outward. Printed hard stops take the hit; the clamp ear trips both D2F switches.
  - Wheels moved 5 mm out to clear the PCB, with wheel hoods.
  - Printed ball caster: 18 mm ball as two glued halves, seat disks of 1.5/2.0/2.5 mm to set ride height.
- The first V2 was too slow to print (8–16 h) and our printer only had PLA, not PETG. **V2 fast:** 1.6 mm walls, 66 mm body height (was 75), open roof window, front/rear two-piece enclosure, bolt-on hammer pods with the pivot moved outward (x = ±96 mm) so the arm sweep needs no wall cut-outs. ≈ 4 h on fast printers.
- Validation (CAD only): every part a valid solid, 0 overlaps across all 120 printed-part pairs, hammer sweep clears, stops engage. Estimated mass ≈ 586 g plus ~26 g of lid/decorations, about 295 g under the 907 g limit.

![Fig. 2: CAD V2 assembled](images/fig02_cad_v2_front.jpg)
*Fig. 2: V2 assembled.*

![Fig. 3: CAD V2 internal layout](images/fig03_cad_v2_internal_layout.jpg)
*Fig. 3: V2 internal layout (PCB, battery at the rear, regulator on the right wall).*

![Fig. 4: Hammer HOME and STRIKE](images/fig04_hammer_home_strike.jpg)
*Fig. 4: Hammer HOME and STRIKE positions, top view.*

---

## 9. Dec 5, 2026: Replacement ESP32-S3 module soldered

**Objectives**
- Remove the dead module, prepare the pads and solder the new ESP32-S3 without bridges.

**Record**
- Bridge plate fix: in the printed pods, the outer post had no insert hole, so the bridge's front screw missed. Kept the pods; drilled a 2.5 mm hole in the post top for an M3 screw straight into the plastic, and reprinted the bridge with the screw lobe moved onto that post.
- First tried solder paste with hot air. Under the microscope the paste was smeared over the solder mask between pads and under the module, and the bottom-row pads had tall, uneven bumps.
  - Risk: paste on the mask turns into solder balls under the module that can short pads or vias, and cannot be cleaned out once the module is down. Tall bumps also make the module rock so edge pads don't touch.
- Decision: hand-solder with the iron instead. Wicked the pads flat and cleaned with IPA. Skipped the center pad: unmelted paste there would prop the module up, and pins 1 and 40 already ground the module. Tacked two opposite corners, checked alignment, then soldered every castellation with flux and thin wire (≈ 330–350 °C), giving extra solder and time to the via pads (2, 4, 13, 14, 17, 21–24, 31–35, 39).
- Before power: 3.3 V ↔ GND no solid beep, pad 1 ↔ ground and pad 2 ↔ 3.3 V beep, no neighbour-to-neighbour beeps, microscope check for bridges.
- Battery divider check (from entry 7): both ends of R27 did **not** beep to the J2 ground hole, confirming the divider had no ground. Fix: a thin wire from R27's ground end to the J2 ground hole.

---

## 10. Dec 7, 2026, 12:30 to 1:45 am: New ESP32 bring-up and proof captures

**Objectives**
- Confirm the new ESP32 is alive, flash the firmware, and capture proof for each subsystem that reports over serial or WiFi.

**Record**
- Bench into the buck module's IN+/IN− terminals, 7.4 V, current limit 0.3 A: **0.029 A, CV mode.** The Mac showed `/dev/cu.usbmodem101`, so the chip and its USB work.
- Installed the ESP32 core in the Arduino IDE (esp32 by Espressif 3.3.12) plus WebSockets 2.7.2 (Markus Sattler) and VL53L1X 1.3.1 (Pololu). Settings: ESP32S3 Dev Module, 8 MB flash, "8M with spiffs", USB CDC On Boot enabled. The sketch compiled (1.07 MB, 31%) and uploaded with a verified hash.
- Boot log (Fig. 5): MCP23017 found at 0x20 and READY (it survived the short), motor PWM on LEDC channels 2–7, speaker PWM ready, WiFi network BTTL_Bot up, HTTP and WebSocket servers up, safety monitor running, `BTTL BOT READY`, motors DISARMED.

![Fig. 5: Boot log](images/fig05_boot_log.jpg)
*Fig. 5: Power-on boot log of the new module: MCP23017 detected, ToF initialization, PWM and WiFi start.*

- **Finding: the new module has no PSRAM.** The boot log says "PSRAM chip is not connected" with the OPI setting, and again after I re-uploaded with QSPI. So it is not the N8R8 the board was designed for. Everything works except the **camera**, which needs PSRAM; the firmware skips it and carries on.
- **Watchdog test** (Fig. 6): the `hang` serial command stops `loop()` on purpose.

```
DEBUG_HANG at 01:25:15.154, task watchdog fired at 01:25:16.671
Δt = 16.671 − 15.154 = 1.517 s   (watchdog set to 1.5 s)                         (Eq. 8)
```

After the reboot the robot came back DISARMED with motor cutoff low.

![Fig. 6: Watchdog test](images/fig06_watchdog_test.jpg)
*Fig. 6: Timestamped watchdog test: loop frozen at 01:25:15.154, watchdog reset at 01:25:16.671.*

- `scan` found 0x20 (MCP23017) and 0x30 (front ToF); `stop` disarmed immediately (Fig. 7).

![Fig. 7: scan and stop commands](images/fig07_scan_and_stop.jpg)
*Fig. 7: I2C scan and the `stop` (disarm) serial command, timestamped.*

- Status page from my phone on BTTL_Bot (Fig. 8), after the R27 ground wire:

```
VBAT = 3.0 × V_pin   (R26 = 100 kΩ over R27 ‖ R31 = 50 kΩ)
battery_pin_mv = 2448  →  VBAT = 3 × 2.448 = 7.34 V   (bench set to 7.4 V)       (Eq. 9)
PWM cap = 6.0 V / VBAT = 6.0 / 7.34 = 81.7 %  → page shows motor_pwm_limit_percent = 81   (Eq. 10)
```

  Also: `reset_reason=6` (task watchdog, from my test), MCP23017 ready with 0 I/O failures, 0 safety trips, piezo resting at ≈ 1950 counts (the mid-rail bias) with ≈ 70–90 counts of noise, speaker PWM ready. `hammer_battery_allowed=no` is expected on the bench (7.34 V is under the 7.4 V hammer lockout). `hammer_l_switches=3`: both left switch inputs read pressed, which is what an unplugged switch looks like.
- Note: the design document's schematic shows R27 = 47 kΩ, but the KiCad files, the board and the firmware all use 100 kΩ / 100 kΩ.

![Fig. 8: Status page](images/fig08_status_page.jpg)
*Fig. 8: /status page read from my phone over the robot's WiFi.*

---

## 11. Dec 7, 2026: CAD fixes

**Objectives**
- Fix the parts that did not fit after printing.

**Record**
- **Regulator bracket rev d** (Fig. 9): I measured the DFR0379 board at **65.26 × 39 mm** (the listing says 66 × 36). New bracket: the board slides in from the rear and stops against a front end stop, so the mounting foot is never in its path.

![Fig. 9: Regulator bracket](images/fig09_regulator_bracket.jpg)
*Fig. 9: Slide-in regulator bracket, rev d.*

- **Top lid and decorations:** a lid over the roof window ("DUAL SMASH", crossed hammers, "TEAM 51"), eyes, side badges and speed lines.
- **Open issue:** the limit switches don't fit the printed pods. The CAD switch was the body only; the real solder tabs and wires stick out behind it into the posts, and there is no wire path to the pod's passage. We mounted the switches by hand.

---

## 12. Dec 7, 2026, evening: PCB in the chassis, nothing moves (J9 open)

**Objectives**
- Mount the PCB in the chassis and test the drive and hammer motors on the bench before using the battery.

**Record**
- Set-up: robot on a box with wheels in the air, hammer arms off. Bench at **8.0 V, 1.0 A** twisted into the buck IN+/IN− terminals (8.0 V because 7.35–7.4 V sits at the hammer lockout). The board booted in the chassis at 21:43:36 with the MCP23017 and PWM ready; all ToF failed because the sensors were unplugged.
- Dashboard on the laptop: ESP32 CONNECTED. Pressing W/A/S/D did nothing.
- Dashboard log analysis:
  - Every drive command was `L=+0% R=+0%`. The dashboard sends speed only while **ARMED**, and the key presses came after a WebSocket reconnect, which always comes back disarmed.
  - Hammers: `FIRE ACCEPTED`, then `STRIKE_TIMEOUT` on both sides ~0.3 s later, but nothing moved.
- Drive and hammer motors share the VBAT → J9 → Q1 → MOTOR_PWR path. I had not installed the required jumper across J9, so the motor-power path was open and the motors could not move. I soldered a short solid-core wire across J9, then checked that the connection beeped and that J9 pin 1 did not beep to ground.
- Fix: soldered a short **solid-core wire** across the J9 pins on the back of the board. J9 now beeps; J9 pin 1 ↔ ground does not.
- Switch readouts at this point (arms at HOME): left `SW HOME` (correct), right `SW FAULT` (both right switches reading pressed, meaning the right STRIKE input was open).

---

## 13. Dec 8, 2026, ~1 to 5 am: Resets after arming

**Objectives**
- Find why the robot beeps, drops WiFi and reconnects shortly after arming.

**Record**
- Symptom: idle current 0.08–0.1 A; after arming and pressing a control, the speaker beeped (current ≈ 0.2 A) and the WiFi dropped and reconnected.
- My first guess was the bench's 1 A limit sagging under motor current. The status page proved that wrong: **`reset_reason=6` (task watchdog)**, with the battery reading a healthy 7.98 V. A brownout would show reset reason 9. So `loop()` was stuck for more than 1.5 s: the safety timer disarmed first (the beep), then the watchdog rebooted the board (the WiFi drop).
- Cause 1: one ToF cable had a wire on the wrong module pad, which **held the I2C bus low**. With it plugged in, the I2C scan found no devices (not even the MCP23017) and took 2.5 s to give up, so `loop()` got stuck on I2C and the watchdog fired. Unplugged, `found 0x20` and `MCP23017: READY` came back.
  - How I located it: measured J5–J8 pin 3 (SDA) and pin 4 (SCL) against ground with the cable plugged in (one line near 0 V), then with the sensor end unplugged, to tell a cable fault from a module fault. Fixed the wire to the correctly labelled pad.
- Cause 2: when the laptop's WiFi link hiccupped, a WebSocket send could wait up to 5 s (the library's TCP timeout), longer than the 1.5 s watchdog. Fixes: cut the WebSockets library timeout from 5000 ms to 200 ms, and skip a send when the socket has no room instead of waiting.
- Hammers: `HAMMER_L_FAULT_STRIKE_TIMEOUT` on most swings at 02:12, then `HAMMER_L_FAULT_BOTH_LIMITS_ACTIVE`. Findings: the left motor turned the wrong way (fixed with `INVERT_HAMMER_L = true` in firmware), a HOME switch held down by the hammer hub caused the both-limits fault, and a loose motor cable stopped the left hammer (the firmware braked it after 300 ms and reported a strike timeout, as designed). An unplugged switch gave the same both-limits fault, which is the designed behavior for a broken switch wire.
- A `Brownout detector` line in that log came from switching the board off, not from a fault.
- ToF mounting: the chassis pockets had no room for the header pins, so the boards went in with bent pins or tape.

---

## 14. Dec 8, 2026, ~11 am to noon: Impact sensor and audio tuning; presentation feedback

**Objectives**
- Make hit detection work and confirm the speaker.
- Update the final presentation from the feedback we got.

**Record**
- Piezo readings from /status (excursion = peak minus the resting baseline):

| Condition | Excursion (ADC counts) |
|---|---|
| At rest | ≈ 70–80 |
| Finger taps | 553, 676, 831 |
| Hard hit | 1947 |

- The original threshold of 900 missed most taps, so I lowered it to **500** (uploaded 11:42). The reset level stays at 450, well above the resting noise.
- Hits also only count inside a window after a FIRE command, which was 300 ms; hits that came later were ignored. Widened it to **1 s** (uploaded 11:49). Replaced the single 1800 Hz hit beep with a short non-blocking "ding-ding" tune. (A `delay()` between notes would stall `loop()` and trip the safety timer and watchdog, as in entry 13.)
- The arm tone played through the speaker, so the amplifier and speaker work.
- ToF after these boots: left (0x31) and rear (0x33) at 11:42; front (0x30), left and rear at 11:49. Right (J7) still not starting at that point.
- Presentation feedback we received (paraphrased): we introduced ourselves and the project well; the slides had far too much text and some was too small; walk the audience through the schematics; bring the robot to show it while talking; animations could help break up information; emphasize how we overcame our challenges. I revised the slides to follow it.

---

## 15. Dec 9, 2026: Final verification and final report

**Objectives**
- Record the final R&V status and finish the final report (due Dec 9, 11:59 pm).

**Record**
- **26 of 28 requirements met.** The 2 not met are the camera ones (video ≥ 10 fps, and round-trip time measured with video running), because the replacement module has no PSRAM.
- Results as recorded in the final report [6]:
  - Robot under 907 g (CAD estimate 612 g).
  - Motors and MOTOR_PWR off within 500 ms of link loss (failsafe set to 300 ms). Motors stayed off over 10 power cycles until armed. ≥ 45 control packets/s with sensor data streaming.
  - Battery reading within ±0.15 V from 6.0 to 8.4 V. Q1 off within 10 ms of MOTOR_CUTOFF_EN low and stays off with the ESP32 in reset. Kill switch stops the motors regardless of firmware. MOTOR_PWR ≥ 6.5 V with all four motors stalled.
  - Drive: 80/80 direction commands correct, average motor voltage ≤ 6.3 V at full throttle, ≥ 0.35 m/s over 2 m.
  - Hammers: HOME → STRIKE ≤ 150 ms, braked within 20 ms of each switch, blocked current ≤ 2.3 A with a fault after 300 ms, unplugged switch treated as pressed, Dual Smash start within 100 ms, 20 strike/reset cycles in a row per hammer.
  - ToF: all four at unique addresses (0x30–0x33) every power-up, within ±30 mm from 50 to 1000 mm, ≥ 10 Hz per sensor on the laptop.
  - Impact/audio: ≥ 18 of 20 strikes detected, ≤ 2 false hits/min while driving, speaker starts within 200 ms of a hit, amplifier silent until enabled.
  - Every keyboard control triggered the correct action, and the hammer states on the page matched the real hammers.
- Evidence recorded in this notebook:

| Requirement | Evidence here |
|---|---|
| 3.3 V rail ±5%, 6.0–8.4 V in, 0–1 A | Entry 4: 9/9 readings, 3.28–3.30 V |
| Watchdog reset on firmware hang | Entry 10: Fig. 6, 1.517 s |
| Battery reading | Entry 10: 7.34 V read with the bench at 7.4 V |
| Disconnected limit switch treated as pressed | Entries 12–13: `SW FAULT` / `BOTH_LIMITS_ACTIVE` with an open switch input |
| Hammer stops after 300 ms and reports a fault | Entry 13: `STRIKE_TIMEOUT` with a loose motor cable |
| Motors stay off until armed | Entries 10 and 12: boots DISARMED, drive commands are 0% until ARM |

- Final report written and submitted (Word + PDF).

---

## 16. Dec 10, 2026: Final firmware, design changes and lessons

**Objectives**
- Flash the final firmware and summarize every change from the design document.

**Record**
- Final firmware flashed on the robot (now in [`firmware/`](../../firmware/)): both hammer motors inverted (`INVERT_HAMMER_L = true`, `INVERT_HAMMER_R = true`), non-blocking WebSocket sends, WiFi join/leave log, the "ding-ding" hit tune, piezo threshold 500 with a 1 s window. Build settings: ESP32S3 Dev Module, PSRAM Disabled, USB CDC On Boot Enabled, and the WebSockets library timeout patched to 200 ms.

![Final robot](../../final-project.jpeg)
*Final robot.*

**Changes from the design document [1]**

| Design document | As built | Why |
|---|---|---|
| AP63203 3.3 V buck (U2) on the PCB | DFRobot DFR0379 (LM2596) module on TP1/TP2, ground on the J2 hole | Both AP63203s died from reverse power through J2; re-test failed (entry 3) |
| ESP32-S3-WROOM-1-N8R8 | ESP32-S3-WROOM-1 without PSRAM (after the Dec 3 short) | Original destroyed (entry 6); camera disabled |
| Arducam OV5640 camera | OV7670 (then disabled) | Availability; no PSRAM on the final module |
| Tattu 800 mAh 45C | Tattu 650 mAh 75C | Sourcing |
| SparkFun piezo | Generic 27 mm disc | Minimum order quantity |
| Kill switch on J9 (motor power only) | Kill switch on the main battery lead; J9 bridged with solid wire | Cuts all power; simpler harness (entries 5, 12) |
| J2 XT30 as marked | Battery cable soldered with + in the hole printed "−" | Reversed footprint (entry 1) |
| Battery divider grounded through TP4 | Extra wire from R27 to the J2 ground hole | TP4 ground trace burned (entries 7, 9) |
| 32 mm wheels, PETG | 43 mm wheels, PLA | Parts delivered; printer only had PLA |
| Impact threshold 900, 300 ms window | Threshold 500, 1 s window | Measured piezo levels (entry 14) |

**Lessons**
1. Check connector footprints against the physical part's markings before the first power-up.
2. Test points that carry power or ground need vias to the planes. A test pad is not a ground.
3. Never probe battery-powered pads live; clip on with the power off.
4. A bench supply's current limit can make a good circuit look bad (entry 4), and a symptom can look like power when it is firmware (entry 13). Read the evidence (`reset_reason`, CC light) before deciding.
5. Via-in-pad on a module footprint starves joints during reflow; check every such pad.
6. Buy the exact module variant the design needs, and check it at first boot (PSRAM).
7. Model real component envelopes in CAD, including solder tabs and wires.

---

## References

[1] A. Saxena and L. Sharma, "Dual Smash: Design Document," ECE 445, University of Illinois Urbana-Champaign, Oct. 2026.

[2] Espressif Systems, "ESP32-S3-WROOM-1 / WROOM-1U Datasheet." [Online]. Available: https://www.espressif.com/sites/default/files/documentation/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf

[3] Texas Instruments, "LM2596 SIMPLE SWITCHER® Power Converter 150-kHz 3-A Step-Down Voltage Regulator," datasheet. [Online]. Available: https://www.ti.com/lit/ds/symlink/lm2596.pdf

[4] Littelfuse, "MINI® 32V Blade Fuse, 297 series, 7.5 A" (typical melting I²t and cold resistance). [Online]. Available: https://www.littelfuse.com/products/fuses-overcurrent-protection/fuses/automotive-fuses/blade-fuses-shunt/mini/297/029707-5wxvn

[5] D. Brooks, "Fusing Current: When Traces Melt Without a Trace," *Printed Circuit Design*, Dec. 1998 (Onderdonk's equation).

[6] A. Saxena and L. Sharma, "Dual Smash: Ant-Weight Battle Bot," ECE 445 Final Report, University of Illinois Urbana-Champaign, Dec. 2026.

[7] DFRobot, "DFR0379 20 W adjustable DC-DC buck converter with digital display," product documentation.

[8] Keysight Technologies, "E3631A Triple Output DC Power Supply" and "34461A Digital Multimeter" user guides.
