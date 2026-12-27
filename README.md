# Automatic motorcycle gear shifter

A real motorcycle gearbox that goes up and down through all four gears by itself.

![The rig running](images/shifting.gif)

[Watch the full 23-second video](images/shifting-full.mp4)

**Bachelor's final-year project, team of 4.** Terna Engineering College, University of Mumbai. January to April 2025.

## How it works

<img src="images/parts.jpg" width="620" alt="The rig from above with six numbered parts">

1. Engine speed sensor, facing the piston
2. Output speed sensor
3. Clutch servo
4. Gear lever servo unit
5. ESP32 controller
6. Relay that cuts the drill

The engine is from a Hero Honda Passion Plus: 97.2 cc, with a 4-speed gearbox. A power drill turns it, so the drill's trigger acts as the throttle. One shift goes like this:

1. The drill speeds up the engine.
2. Two sensors track the engine speed and the output speed.
3. Above 2,000 rpm it shifts up. Below 1,000 rpm it shifts down.
4. A relay cuts power to the drill, and the clutch and gear lever servos move. The code allows 1.4 seconds for this.
5. The drill gets its power back.

## What I did

- Took the engine apart and removed the cylinder head, so a sensor could face the piston and read engine speed.
- Built all of the mechanical hardware by hand, mostly from spare metal. No CAD and no 3D printing.
- Chose and mounted the servos and both speed sensors, and wired them to the ESP32.
- Helped tune the timing. My teammates wrote most of the original code.

| Clutch servo mount | Output sensor bracket | Gear lever unit |
| --- | --- | --- |
| ![Clutch servo mount](images/c1.jpg) | ![Output sensor bracket](images/c2.jpg) | ![Gear lever unit](images/c3.jpg) |

## Gear test

We ran the engine at 1,700 rpm and read the output speed in each gear.

| Gear | Output speed | Ratio |
| --- | --- | --- |
| 1 | 210 rpm | 8.1 : 1 |
| 2 | 380 rpm | 4.5 : 1 |
| 3 | 545 rpm | 3.1 : 1 |
| 4 | 705 rpm | 2.4 : 1 |

## What broke

**Turning the engine.** We weren't allowed to use fuel.

| Try | What happened |
| --- | --- |
| Sewing-machine motor with a belt | It spun the engine, but we had to give it up |
| Motor welded to the shaft | The two would not line up |
| Power drill clamped onto the input shaft | Worked, and its trigger gave us speed control |

| Taking the engine apart | Belt drive test | Inside the drill |
| --- | --- | --- |
| ![Cylinder head coming off the engine](images/teardown.jpg) | ![Sewing-machine motor spinning the engine with a belt](images/belt.gif) | ![The power drill opened up](images/drill-open.jpg) |

**Moving the gear lever.** We tried a solenoid, several servos and a rack and pinion. A servo pushing directly on the lever worked best.

<img src="images/lever-test.jpg" width="520" alt="Early setup with the servo beside the gear lever">

**Reading the speed.** Hall effect sensors with a magnet did not work for us. We changed to inductive sensors, which detect metal without touching it.

**Timing.** At first the power cut, the clutch and the lever fired at random moments. We calibrated the sensors and kept retuning until every step worked together.

## Result

In the final demo it shifted up and down through all four gears on its own.

## Parts and wiring

| Part | Model |
| --- | --- |
| Controller | ESP32-WROOM-32 |
| Servos | 2 x Tower Pro MG995 |
| Speed sensors | 2 x LJ12A3-4-Z/BX inductive sensor |
| Drive | 220 V power drill, switched by a relay |

The whole project cost about 17,000 rupees (around 200 US dollars).

![Circuit diagram](images/circuit.png)

## Code

**[code/original_2025](code/original_2025)** is the code from our final report. It has two weak spots:

- It restarts the ESP32 after every shift, which wipes its count of gears. So it doesn't know which gear it is in, or that 4th is the last one.
- It sends both servos their command at the same moment, so nothing in the code makes the clutch go first.

**[code/improved](code/improved)** is a new version from December 2026 that fixes both:

- The clutch opens first, then the lever moves. A shift is planned to take 0.95 seconds.
- No restarts. It stops at 1st and 4th.
- After each shift it compares the engine and output speeds with the gear test above, to check that the gear really changed. After two missed shifts in a row, it stops trying.

**The improved version has not been run on the rig.** It passes a [small simulation](code/improved/test/simulate.cpp) with missed shifts, a jammed lever and a wrong saved gear. The servo angles would still need to be set on the real rig. An AI assistant (Claude) wrote it, using our logic and test numbers.

## Paper

I was first author of our review paper, "Review of Automated Motorcycle Gear Shifter", presented at ICERI-2025 (virtual conference) in March 2025.

## Team

Pratham Waghela, Gautam Mishra, Uday Rathi and Digvijay Bagal. Guide: Prof. Vikram Vyawahare.
