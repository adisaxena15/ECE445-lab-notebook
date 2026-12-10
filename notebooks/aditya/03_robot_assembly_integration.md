# Robot Assembly and Integration

## 2026-11-18 — V1 Parts and Assembly Preparation

Our robot parts were printed, the components had arrived, and we labeled where the parts were meant to go. Laksh handled the printing. I helped organize the components and plan their placement. We used this first arrangement as V1 and ended the day with the robot parts and components ready for assembly.

## 2026-12-05 — Robot Assembly and Chassis Revision

While Laksh resoldered the ESP32, I worked on assembling the robot. I assembled the hammers, wheels, and motors and considered how the switches, crimp terminals, and motor wiring would fit into the chassis.

We were using an external 3.3 V regulator after the on-board regulator failed, so I revised and reprinted the chassis form to make room for it. Laksh was responsible for the power subsystem. We ended the day with the mechanical parts assembled and a chassis that could accommodate the revised power arrangement.

## 2026-12-06–07 — Integration, Wiring Fixes, and Final Assembly

We tested the newly soldered ESP32 with the robot’s subsystems. Some sensors were intermittent, and the hammers were not always striking correctly. We traced these problems to wiring and connections that could move in their holders.

I secured the crimp-terminal socket connections in their plastic holders with hot glue so the wires would stay in place. Laksh worked on the new power subsystem. We worked together on the final assembly, added the Team 51 logo and other finishing details, and mounted the PCB in the chassis.

We could demonstrate the subsystems individually using a bench supply, but the power subsystem still needed final verification. The replacement ESP32 did not have PSRAM, so we removed the camera from the final build. This was a hardware limitation of the replacement controller; I had previously brought up and demonstrated the camera subsystem.

## 2026-12-08 — Live Demonstration

We connected the power subsystem and demonstrated the robot in front of our professor. I showed the robot moving forward and backward and activating a hammer strike. Three of the four sensors were working during the demonstration.

The speaker played a two-tone sound at power-up and in response to impact detection. We ended with a live demonstration of the robot’s drive, hammer, sensor, and audio behavior. The camera was not part of this final demonstration because the replacement ESP32 lacked PSRAM.