# Robot Assembly and Integration

## 2026-11-18 — V1 Parts and Assembly Preparation

Our robot parts were 3D printed, the components had arrived, and we labeled where the components were intended to go. Laksh handled the printing work. I helped with the component placement and organization. We treated this arrangement as our first robot version, V1.

## 2026-12-05 — Robot Assembly and Chassis Revision

While Laksh resoldered the ESP32, I worked on assembling the robot. I assembled the hammers, wheels, and motors. I also revised and reprinted the chassis form to make room for the external regulator, which Laksh was responsible for.

I worked through the physical layout and how the crimp terminals, switches, and motor wiring would fit into the robot. We ended the day with the main mechanical parts assembled and a chassis design that could accommodate the regulator.

## 2026-12-06–07 — Integration, Wiring Fixes, and Final Assembly

We spent these days testing the newly soldered ESP32 and integrating the subsystems. Some sensors were intermittent, and the hammers were not always striking correctly. We traced those problems to wiring issues.

I secured the crimp-terminal socket connections in their plastic holders with hot glue so the wires would not move. Laksh handled the new power subsystem. We worked together on the final assembly, finishing touches, Team 51 logo, and mounting the PCB in the chassis.

We were able to demonstrate the subsystems individually using a bench supply. The replacement ESP32 did not have PSRAM, so we had to remove the camera subsystem, even though I had previously gotten the camera working. We ended the integration work with the other subsystems available for testing, while the power subsystem still needed its own final verification.

## 2026-12-08 — Live Demonstration

We connected the power subsystem and demonstrated the robot in front of our professor. I showed the robot moving forward and backward and activating a hammer strike. Three of the sensors were working during the demonstration.

The speaker played a two-tone sound at power-up and in response to impact detection. We ended with a live demonstration of the main robot functions, though one of the four sensors was not working during the demo and the camera had been removed because the replacement ESP32 lacked PSRAM.