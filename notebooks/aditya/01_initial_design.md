# Initial Design, Schematics, and System Architecture

## 2026-09-10 — From Battleship to BattleBots

Our first idea was a Battleship project, but it was rejected. While we were working on assignments in lab, we started discussing a BattleBots robot instead. We ended the session with a new project direction to research.

## 2026-09-15 — Finalizing the Robot Concept

We finalized the overall robot concept and discussed what it should look like and how we could control it. I looked at previous projects for references and researched approaches to controlling a robot. We settled on a laptop-controlled robot with an ESP32-S3, a drivetrain, and two independently controlled hammers.

## 2026-09-16 — Project Proposal Submitted

We submitted our proposal describing the robot structure and the two-hammer concept. We outlined a sub-2 lb robot with wireless laptop control, differential drive, and a camera and distance sensors to help the driver understand the surroundings. We also discussed the main design goals: keep the robot controllable during a match, operate the hammers independently or together, and disable the motors if the control connection was lost.

## 2026-09-17 — Components, Sensors, and Stretch Goals

After doing independent research, I narrowed down the component and sensor choices and worked out how the subsystems could fit together. I finalized the hammer switching idea and decided to use four time-of-flight sensors around the robot to measure its surroundings.

We also identified stretch goals: adding a spring mechanism to the hammers and triggering a strike automatically based on sensor detection. We ended the session with the main subsystem plan and these stretch goals to consider as the design developed.

## 2026-09-18 — System Architecture and Block Diagram

I worked through the system architecture and how to represent it in a block diagram. I treated the ESP32-S3 as the central controller: it would receive commands from the laptop over Wi-Fi, collect camera and sensor data, and control the drivetrain and hammers.

I organized the design around the driver interface and sensing, drivetrain and weapons, and power and safety. This helped me map the communication and control connections between the laptop, ESP32-S3, camera, four sensors, motor drivers, and power circuitry.

## 2026-09-20 — Architecture Follow-Up

I continued refining the block diagram and checking how the subsystems would connect. I focused on how the controller would coordinate laptop commands, camera and distance data, and the motor-control signals. I used the architecture to guide the next step: turning the subsystem plan into a schematic.

## 2026-10-01–04 — Schematic and PCB Design

I started the KiCad schematic and spent the next several days developing the PCB design. I worked on the ESP32-S3 core, reset and boot connections, USB-C programming, power conversion from the 2S battery, and the TB6612FNG drivetrain driver.

I also worked through the subsystem connections, pull-up resistors, and resistor values. The design included a 3.3 V rail for the controller and electronics, a battery-powered motor rail, and decoupling capacitors. I ended this work period with the main schematic and PCB blocks in place and the connections substantially finalized for review.

## 2026-10-07 — PCB Connections and ERC Checks

I completed and reviewed the connections in the PCB design software. I ran the electrical rules check and looked for ERC errors before preparing the fabrication files. I ended the session with the design ready for the Gerber-submission step.

## 2026-10-08 — Gerber Submission

I spoke with our TA about submitting the Gerber files so the PCB could be printed. This was the transition from completing the design in KiCad to getting the board fabricated.

## 2026-10-12 — CAD Design of the Robot

I sat with Laksh to work on the final robot CAD design. I contributed to decisions about how the parts should fit together and how the robot would turn out. Laksh handled the printing work. We ended with a physical design direction that we could use to prepare the robot parts.

## 2026-10-13 — Browser Control and ESP32 Research

I spent time researching the browser interface and how the ESP32 would provide Wi-Fi control. I checked that the ESP32-S3 we planned to order supported Wi-Fi and had PSRAM for the camera. This helped confirm what the controller needed to support before we moved further into firmware and hardware integration.