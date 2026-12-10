# Project proposal and initial requirements

**Record created:** 2026-12-10  
**Event date:** 2026-09-16 (proposal date)  
**Record status:** Retrospective reconstruction  
**Basis:** ECE445 Project Proposal (dated 2026-09-16) and `RFA.txt`

## Objective

Define the project concept, system blocks, and initial measurable requirements for the team's Fall 2026 ECE 445 battlebot.

## Record of work / design intent

The team proposed **Dual Smash**, a remotely controlled antweight battlebot with two side-mounted horizontal hammer arms. The hammers were intended to operate independently or together. The project plan also included differential drive, a laptop-based Wi-Fi control interface, an onboard camera, four VL53L1X time-of-flight sensors, a custom PCB, and a 2S LiPo battery. The chassis was to include low-clearance wedgelets/skids, with heavier parts kept low to improve stability.

The proposal set a maximum robot mass of 2 lb and described these principal requirements:

- Laptop commands control forward, reverse, and turning.
- Each hammer repeatedly strikes and resets; simultaneous Dual Smash starts within 100 ms.
- Camera video is available for a full two-minute match.
- Four ToF sensors initialize with distinct I²C addresses and provide distance readings.
- Drive and weapon outputs default to a safe state and disable within 500 ms of Wi-Fi control loss.
- A manual emergency stop and motor power cutoff are included.

The preliminary risk calculation used a hammer mass of 0.08 kg and arm length of 0.10 m, with rotational inertia estimated on the order of 10⁻⁴–10⁻³ kg·m² depending on mass distribution. The proposal treated actuator torque and speed as an item to verify against the selected actuator's torque-speed curve.

## Design decisions and open questions

At this stage these were proposed requirements and component choices, not completed verification. The selected actuator, final mass, actual chassis geometry, battery runtime, and measured hammer performance still required confirmation. Later records use different camera model names; verify the part on the assembled hardware before updating the design history.

## Figures and attachments

- Attach the proposal block diagram and cite it here as Figure 1.
- Attach the first mechanical layout or hammer sketch if available.
- Preserve proposal references and relevant component datasheets in `references/`.
