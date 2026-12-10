# PCB, Firmware, and Subsystem Testing

## 2026-10-19 — First PCB Soldering Attempt

Our first PCB kit arrived, and Laksh and I brought it to the lab to begin soldering. We realized that we did not have a stencil frame, which made it difficult to apply solder paste reliably. We stopped for the day rather than continue with an unreliable setup. We left the PCB work on hold until we could improve the stencil setup.

## 2026-11-02 — Battery Subsystem and U2 Failure

Laksh and I worked in the lab on the battery subsystem. We manually soldered the parts and used test points to check the circuit. During testing, we found an issue with the PCB markings at J2: the current was flowing in the opposite direction from what we expected, and U2 was damaged.

After identifying the failure, we handed the further PCB debugging to Laksh. We ended the session knowing that the J2 marking/polarity issue needed to be addressed before we could continue testing the power subsystem.

## 2026-11-09–10 — Firmware Architecture and Control Behavior

Laksh and I discussed how the firmware would integrate with the motors and the rest of the robot. I designed the control behavior for the drivetrain and hammers, the external safety logic, and the WebSocket connection to the ESP32.

We worked through how commands would reach the robot and how the software would coordinate motor control, hammer behavior, and safety. Laksh was responsible for soldering the PCB kit. We ended with a firmware and integration plan to guide implementation.

## 2026-11-30–2026-12-01 — Third PCB Soldering Attempt

We made another attempt at soldering the PCB. I helped tape the board in place and position the stencil before applying solder paste. Laksh handled attaching the components.

The board was left overnight, and the solder paste dried, so we had to start the soldering process again on December 1. We ended with the board reworked and ready for the next round of subsystem testing.

## 2026-12-02–03 — Camera and Sensor Subsystem Tests

Laksh and I spent about 12 hours in the lab each day testing the robot’s subsystems one at a time. I wired and brought up the camera, which was the subsystem I was responsible for, and got it working. I also got the four distance sensors working; our firmware detected all four sensors.

Laksh handled testing the ESP and MCP. We ended the sessions having verified that the camera and four sensors could work, while controller and MCP testing continued separately.

## 2026-12-04 — Power Subsystem Test and ESP32 Failure

While we were connecting the power subsystem, we damaged the ESP32. We concluded that two things contributed: we used the multimeter’s continuity mode on a powered circuit, and we were using test point 4 as the true ground even though it was not suitable for that role.

After we debugged the issue and determined that the ESP32 had been damaged, we paused work for the day. We needed to resolder the ESP32 before continuing integration.