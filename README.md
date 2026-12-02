# TrashRobo: Autonomous Floor Trash Collecting Robot

**TrashRobo** is an autonomous, dual-mode (Autonomous + Wi-Fi Web Manual) indoor floor-cleaning and waste-collecting robot built using a **NodeMCU (ESP8266)** microcontroller. Designed as a low-cost academic prototype (total hardware cost: **৳2,265 BDT**), it detects ground-level litter, sweeps it into an onboard basket using counter-rotating brushes and a servo-driven scoop, avoids obstacles, and triggers an audio-visual alert when the bin is full.

---

## Demo Video

* **Project Demonstration Video:** [Watch TrashRobo Demo on Google Drive](https://drive.google.com/drive/folders/14OdEWWrWBl75Np0K36azUfdgn2-e8diq?usp=drive_link)  
 
---

## Key Features

* **Dual Operating Modes:**
  * **Autonomous Mode (Default):** Wanders indoor spaces while continuously scanning the floor for litter and avoiding front obstacles.
  * **Manual Web Control Mode:** Hosts a local Wi-Fi Access Point (`TrashRobo`, password: `password123`) with a mobile-friendly web interface (`http://192.168.4.1`) for directional driving, manual scoop triggering, and mode switching.
* **Three-Stage Litter Collection:**
  1. **Detection:** Ground-facing IR sensor (`A0`) detects small floor debris.
  2. **Sweeping & Rushing:** Dual counter-rotating mini DC brushes sweep debris inward while the robot drives forward for `800 ms`.
  3. **Scooping:** An `SG90` micro servo lifts the front scoop (`0°` $\rightarrow$ `180°` $\rightarrow$ `0°`) to dump litter into the rear storage basket.
* **Obstacle Avoidance:** Front-mounted `HC-SR04` ultrasonic sensor (`D0` / `D7`) stops the robot within `15 cm` of walls or furniture, reverses briefly, and pivots away.
* **Full-Basket Alert System:** An upper-basket IR sensor (`D3`) monitors fill level. If blocked continuously for `5 seconds`, the robot halts and triggers an Active-LOW buzzer and red LED (`D6`) until emptied.

---

## Repository Contents

| File | Description |
| :--- | :--- |
| [`CSE438_TrashRobo_Final_Report_23101089_23101091_23101094.pdf`](./CSE438_TrashRobo_Final_Report_23101089_23101091_23101094.pdf) | Complete CSE 438 final project report (chapters, surveys, CEP mapping, and references) |
| [`TrashRobo Final code.ino`](./TrashRobo%20Final%20code.ino) | NodeMCU ESP8266 Arduino C++ firmware (autonomous logic + Wi-Fi web server) |
| [`circuit_diagram.png`](./circuit_diagram.png) | Full hardware circuit and wiring schematic (Cirkit Designer) |
| [`TrashRobo Hardware Contribution (Ashikur Rahman Anik).pptx`](./TrashRobo%20Hardware%20Contribution%20(Ashikur%20Rahman%20Anik).pptx) | Presentation slides covering hardware, circuit design, chassis, and Wi-Fi setup (ID: 23101091) |
| [`TrashRobo Software Contribution (Tanjida Sultana Maria).pptx`](./TrashRobo%20Software%20Contribution%20(Tanjida%20Sultana%20Maria).pptx) | Presentation slides covering autonomous algorithm, litter detection, and alerts (ID: 23101094) |
| [`TrashRobo Survey Contribution (Sheikh Mainul Islam).pptx`](./TrashRobo%20Survey%20Contribution%20(Sheikh%20Mainul%20Islam).pptx) | Presentation slides covering Survey 1, Survey 2, user needs, and literature review (ID: 23101089) |
| [`TrashRobo Survey 1 (Responses).xlsx`](./TrashRobo%20Survey%201%20(Responses).xlsx) | Anonymized stakeholder survey responses from departmental administrative officers ($n=9$) |
| [`TrashRobo Survey 2 (Responses).xlsx`](./TrashRobo%20Survey%202%20(Responses).xlsx) | Anonymized post-demonstration user feedback responses ($n=20$) |
| [`Components_List.docx`](./Components_List.docx) | Complete hardware Bill of Materials (BOM) and cost breakdown |
| [`Circuit_Connections.docx`](./Circuit_Connections.docx) | Step-by-step wiring, safety checks, and pinout guide |

---

## Hardware Components & Cost Breakdown

| Component | Quantity | Purpose | Cost (BDT) |
| :--- | :---: | :--- | :---: |
| NodeMCU ESP8266 (CP2102) | 1 | Main microcontroller & Wi-Fi web server | ৳420 |
| L298N Dual H-Bridge Motor Driver | 1 | Differential drive motor control | ৳180 |
| TT Gear Motors + Wheels | 2 | Left & right differential drive | ৳240 |
| Caster Wheel | 1 | Front/rear chassis balance | ৳45 |
| Mini DC Brush Motors (3V–6V) | 2 | Counter-rotating inward litter sweepers | ৳120 |
| SG90 Micro Servo Motor | 1 | Scoop lifting mechanism | ৳160 |
| HC-SR04 Ultrasonic Sensor | 1 | Front obstacle detection | ৳95 |
| IR Obstacle Avoidance Sensors | 2 | Floor trash detection & basket-full detection | ৳120 |
| LM2596 DC-DC Buck Converter | 1 | Steps 7.4 V battery down to regulated 5.0 V | ৳90 |
| 18650 Li-Ion Cells (3.7V) + 2-Slot Holder | 2 + 1 | 7.4 V rechargeable power source | ৳350 |
| 2N2222 NPN Transistor + 1N4007 Diode | 1 + 1 | Brush motor switching & back-EMF protection | ৳15 |
| Active Buzzer + Red LED + Resistors | 1 + 1 + 4 | Full-basket alert & ultrasonic echo voltage divider | ৳30 |
| Breadboard, Jumper Wires, Switch & Chassis | — | Structural frame & circuit prototyping | ৳400 |
| **Total** | | | **৳2,265** |

---

## Pinout & Wiring Summary

> **Boot Safety Note:** Keep the basket empty at startup so pin `D3` (`GPIO0`) stays `HIGH`, and always disconnect the battery switch before connecting USB to a PC.

| NodeMCU Pin | Connected Component | Notes |
| :--- | :--- | :--- |
| `Vin` / `GND` | Regulated `5V` / Main `GND` Rail | Powered via LM2596 buck converter (`5.0 V`) |
| `3V3` | Secondary `3.3V` Breadboard Rail | Powers IR sensors and alert module |
| `A0` | Trash IR Sensor (`OUT`) | Ground-facing litter detection |
| `D0` | HC-SR04 `Trig` | Direct trigger signal |
| `D1` | L298N `IN1` + `2N2222` Base (`220 Ω`) | Shared left motor forward & brush motor control |
| `D2` | L298N `IN2` | Left motor reverse |
| `D3` | Basket-Full IR Sensor (`OUT`) | Must remain `HIGH` (unblocked) at boot |
| `D4` | SG90 Servo Signal | Powered from `5V` rail for full torque |
| `D5` | L298N `IN3` | Right motor forward |
| `D6` | Buzzer `I/O` + Red LED Cathode (`330 Ω`) | Active-LOW alert (`VCC` / Anode tied to `3.3V`) |
| `D7` | HC-SR04 `Echo` | Via `1 kΩ` / `2 kΩ` voltage divider (`5V` $\rightarrow$ `3.3V`) |
| `D8` | L298N `IN4` | Right motor reverse (pulled `LOW` at boot by L298N) |

---

## Getting Started

1. **Hardware Assembly:** Follow `Circuit_Connections.docx` to calibrate the LM2596 buck converter to **5.0 V** before connecting the NodeMCU, sensors, and actuators.
2. **Firmware Upload:**
   * Open `TrashRobo Final code.ino` in the **Arduino IDE**.
   * Install the **ESP8266 Board Package** and select **NodeMCU 1.0 (ESP-12E Module)**.
   * Ensure the battery power switch is **OFF**, connect the NodeMCU via micro-USB, and upload the sketch.
3. **Operation:**
   * Unplug the USB cable, clear the basket sensor, and turn the main battery switch **ON**.
   * TrashRobo starts immediately in **Autonomous Mode**.
   * To control manually, connect a phone or laptop to the Wi-Fi network **`TrashRobo`** (Password: **`password123`**) and open **`http://192.168.4.1`** in any web browser.

---

## Team Members & Contributions

* **Sheikh Mainul Islam** (`ID: 23101089`) — System architecture, mechanical chassis & two-level layout, hardware assembly, and integration testing.
* **Ashikur Rahman Anik** (`ID: 23101091`) — Circuit design, power regulation, wiring schematics, sensor calibration, and documentation.
* **Tanjida Sultana Maria** (`ID: 23101094`) — Embedded C++ firmware, autonomous state machine, ESP8266 Wi-Fi web control interface, and algorithm design.

**Department of Computer Science & Engineering**  
**University of Asia Pacific (UAP)**
