# PCB, Firmware, and Subsystem Testing

## 2026-10-19 — First PCB Soldering Attempt

Our first PCB kit arrived, and Laksh and I brought it to the lab to begin assembly. We realized we did not have a frame for the stencil, so we could not hold it in place well enough to apply solder paste reliably. We stopped for the day rather than continue with a poor setup. We left the board unassembled while we worked out how to improve the stencil process.

## 2026-11-02 — Battery Subsystem and U2 Failure

Laksh and I worked on the battery subsystem and used the PCB test points while checking the circuit. We found that the J2 connector markings did not match the connector polarity, so the board was powered in the opposite direction from what we intended. The AP63203 regulator at U2 was damaged during this work.

We stopped using the J2 connector as originally laid out and handed the further PCB debugging to Laksh. We ended the session knowing that the polarity problem had to be corrected before we could safely continue powering the board.

## 2026-11-09–10 — Firmware Architecture and Control Behavior

Laksh and I discussed how the firmware would integrate with the motors and the rest of the robot. I designed the control structure for the drivetrain and hammers, the external safety logic, and the WebSocket connection between the browser interface and the ESP32.

I planned for the robot to start disarmed, require an explicit arm command, and stop motor output if control packets stopped arriving or the WebSocket disconnected. We also worked through how commands for driving and the two hammers would be handled. Laksh continued with PCB soldering while I focused on firmware behavior and integration.

## 2026-11-30–2026-12-01 — Third PCB Soldering Attempt

We made another attempt at soldering the PCB. I taped the board in place, helped position the stencil, and helped with the solder-paste application. Laksh handled attaching the components.

The paste application initially worked, but we left the board overnight and the solder paste dried. We returned on December 1 and had to redo the process from the beginning. We ended with the board reworked and ready for subsystem bring-up.

## 2026-12-02–03 — Camera and Sensor Subsystem Tests

Laksh and I spent about 12 hours in the lab each day testing the subsystems one at a time. I wired and brought up the camera subsystem and got it working. The hardware we tested used an OV7670 camera, and the firmware provided camera and status endpoints over Wi-Fi.

I also got all four VL53L1X time-of-flight sensors working. Their XSHUT lines let the firmware bring them up one at a time and assign separate I²C addresses; the firmware could then detect all four sensors. Laksh handled the ESP32 and MCP23017 testing, while I focused on the camera and sensor peripherals. We ended these sessions with the camera and all four sensors demonstrated as working.

## 2026-12-04 — Power Integration and ESP32 Failure

While we were connecting the power subsystem, we damaged the ESP32. We concluded that the multimeter’s continuity mode had been connected to a live, powered circuit and that test point 4 had been used as the true ground even though it was not suitable for that current path.

Our later analysis showed that the regulator-area ground path around TP4 was inadequate. The event damaged the ESP32, so we stopped work for the day after identifying the failure. The controller needed to be replaced before we could continue integration.