# Initial Design, Schematics, and System Architecture

## 2026-09-10 — From Battleship to BattleBots

Our first idea was a Battleship project, but it was rejected. During lab, while we were working on assignments, we started discussing a BattleBots robot as a new project direction. We ended the discussion with a new concept to research and develop.

## 2026-09-15 — Finalizing the Robot Concept

We finalized the direction for the robot and discussed how it could look and operate. I researched ways to control a robot and used previous projects as references for what might work. We settled on a laptop-controlled bot with an ESP32-S3, a drive system, and two independently controlled hammers.

## 2026-09-16 — Project Proposal Submitted

We submitted our project proposal with the robot structure and our initial two-hammer concept. We also discussed the goals we wanted the design to meet, including remote control, movement, and operating the two hammers independently or together. The proposal gave us a starting point for the detailed subsystem design.

## 2026-09-17 — Components, Sensors, and Stretch Goals

After doing independent research, I narrowed down the components and sensors and worked out how the subsystems would fit together. I finalized the hammer switching concept and decided to use four sensors to help us understand the robot’s surroundings.

We also discussed stretch goals. These included adding a spring mechanism to the hammers and having the robot trigger a strike automatically based on sensor detection. We ended the session with the main subsystem plan and a list of features to investigate further.

## 2026-09-18 — System Architecture and Block Diagram

I worked through how the main parts of the robot would connect in the system architecture. I treated the ESP32-S3 as the central controller: it would receive commands from the laptop over Wi-Fi, read the camera and distance sensors, and control the drivetrain and hammer mechanisms.

I organized the design into the controller and driver interface, sensing, drivetrain and weapons, and power and safety. This gave us a structure for the block diagram and helped identify the connections each subsystem would need.

## 2026-09-20 — Architecture Follow-Up

I continued refining the block diagram and the connections between the controller, sensors, motor drivers, laptop interface, and power system. I used this work to check that the planned subsystems could fit into one robot and that the controller would have the required communication and control connections.

We ended with an architecture to guide the schematic work. The available notes do not record a separate new design decision from this session.

## 2026-10-01–04 — Schematic and PCB Design

I began the KiCad schematic and spent the next several days developing and finalizing the PCB design. I worked through how the ESP32-S3, reset and decoupling circuitry, USB-C programming connection, power conversion, motor driver, and I/O expansion would connect.

I also reviewed the pull-up resistors and resistor values needed in the design. I used this period to connect the subsystems on the schematic and check that the board design supported the robot’s controller, sensors, motors, and power requirements. I ended the design period with the PCB design substantially finalized for review.

## 2026-10-07 — PCB Connection and ERC Checks

I worked through the PCB connections in the design software and checked that the nets were connected as intended. I ran the electrical rules check and reviewed the design for ERC errors before moving on to fabrication files.

## 2026-10-08 — Gerber Submission

I spoke with our TA about submitting the Gerber files so the PCB could be printed. This was the handoff point from the KiCad design work toward fabrication.

## 2026-10-12 — CAD Design of the Robot

I worked with Laksh on the CAD design for the final robot. I contributed to decisions about how the bot would look and how its parts would fit together. Laksh handled the printing work. We ended with a design direction for the robot’s physical layout.

## 2026-10-13 — Browser Control and ESP32 Research

I independently looked into the browser interface and the ESP32 Wi-Fi connection we would use for control. I checked that the ESP we planned to order supported Wi-Fi and had PSRAM for the camera. I ended the research with a better understanding of the controller requirements for the camera and browser interface.