# Automatic motorcycle gear shifter

A real 125 cc motorcycle gearbox that goes up and down through all five gears by itself.

![The rig running](images/shifting.gif)

[Watch the full 23-second video](images/shifting-full.mp4)

**Bachelor's final-year project, team of 4.** Terna Engineering College, University of Mumbai. About three months from buying the engine to the final demo, finished in 2025.

## How it works

<img src="images/parts.jpg" width="620" alt="The rig from above with six numbered parts">

1. Engine speed sensor, facing the piston
2. Output speed sensor
3. Clutch servo
4. Gear lever servo unit
5. ESP32 controller
6. Relay that cuts the drill

A power drill turns the engine, so its trigger acts as the throttle. One shift goes like this:

1. The drill speeds up the engine.
2. Two sensors track the engine speed and the output speed.
3. At a set engine speed, the relay cuts power to the drill.
4. The clutch servo opens the clutch, then the other servo moves the gear lever.
5. The drill gets its power back.

## What I did

- Took the engine apart and removed the cylinder head, so a sensor could face the piston and read engine speed.
- Built all of the mechanical hardware by hand, mostly from spare metal. No CAD and no 3D printing.
- Chose and mounted the servos and both speed sensors, and wired them to the ESP32.
- Helped tune the timing. My teammates wrote most of the code.

| Clutch servo mount | Output sensor bracket | Gear lever unit |
| --- | --- | --- |
| ![Clutch servo mount](images/c1.jpg) | ![Output sensor bracket](images/c2.jpg) | ![Gear lever unit](images/c3.jpg) |

## What broke

**Turning the engine.** We weren't allowed to use fuel.

| Try | What happened |
| --- | --- |
| Sewing-machine motor on a 1:2 pulley | Failed |
| Motor welded to the shaft | The two would not line up |
| Power drill clamped onto the input shaft | Worked, and its trigger gave us speed control |

**Moving the gear lever.** We tried several servos and a rack and pinion. A servo pushing directly on the lever worked best.

**Timing.** The power cut, the clutch and the shift have to happen in order, very quickly. At first they fired at random moments. We calibrated the sensors and kept retuning until every step ran in sequence.

## Result

In the final demo it shifted up and down through all five gears on its own.

We did not measure how long each shift takes. That is the first thing I would add.

## Paper

I was first author of our review paper, "Review of Automated Motorcycle Gear Shifter", presented at ICERI-2025 (virtual conference) in March 2025.

## Team

Pratham Waghela, Gautam Mishra, Uday Rathi and Digvijay Bagal. Guide: Prof. Vikram Vyawahare.
