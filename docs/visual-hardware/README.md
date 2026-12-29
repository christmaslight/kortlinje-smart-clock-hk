# KORTLINJE Smart Clock HK | Step-by-step hardware guide
**San Ngan Photography** · v1.0.0-rc.1 documentation review

[繁體中文（香港）](README.zh-HK.md) · [A4 printable wiring reference (zh-HK)](../kortlinje-wiring-reference.zh-HK.pdf) · [Parts and tools budget (zh-HK)](../SHOPPING.zh-HK.md)

This is the step-by-step companion to the public firmware candidate. Use the [functional wiring diagram](../04-wiring-reference.png); it does not identify individual solder pads. The original private modification has been used successfully, but the public firmware and this revised wiring guide have not yet been independently built and tested. This is **not a universal cut-and-solder template**. PCB revisions, power design and pad orientation must be verified. Do not modify the mains adapter. Disconnect the original low-voltage adapter, batteries and ESP32 USB before soldering or making continuity measurements.

> **Experimental DIY project — proceed at your own risk.** This modification involves opening the enclosure, soldering and altering the original low-voltage electronics. It is not a plug-and-play kit or an independently validated hardware design. It may permanently damage the clock or affect its warranty. Verify your own PCB revision, wiring, isolation and power supply before proceeding; stop if you cannot do so safely. Never modify the mains adapter. This project is not affiliated with IKEA.

**Bus data is Citybus only; KMB and other operators are not supported.**

**Not supported in this version:** The original physical buttons and beeper/buzzer are not wired to or controlled by the ESP32. There is no ESP32-controlled audible alarm, snooze button or physical mode switching. Use the local web dashboard instead. The original controller and its beeper may remain connected to each other, so its original alarm or power-on beep may still sound independently. The original indoor temperature/humidity sensor is not integrated; diagnostic sensor readings are mock data.

## 1. Prepare the parts
- IKEA KORTLINJE with three VK1640 driver ICs.
- ESP32-S3 dev board with 16 MB flash, 8 MB OPI PSRAM and a USB-to-UART port.
- 2 × 74AHCT125 DIP-14, 2 × DIP-14 sockets, 2 × 100 nF ceramic capacitors marked 104.
- Perfboard, pin headers, small insulated wires, solder and flux, temperature-controlled soldering iron, multimeter, USB data cable. Logic analyser optional but useful for diagnosis.
- A verified regulated power design sized for the clock **and** Wi-Fi peak current. Do not assume the original adapter can supply both.

## 2. Flash the ESP32 independently
Before connecting the original PCB, use the public browser USB installer or the verified USB first-flash binary. Fully isolate the development board from the clock and its power. Confirm that Wi-Fi setup and the local dashboard work. Do not use the full first-flash image for OTA updates.

Stop here if the ESP32 cannot boot reliably or its exact memory variant is unknown. See the companion root installation guide.

## 3. Assemble the six-channel level shifter
The ESP32 sends 3.3 V signals, while the original driver circuit runs near 5 V. Each 74AHCT125 translates four independently controlled inputs when supplied with regulated 5 V. Never feed a 5 V output into an ESP32 GPIO.

DIP-14 orientation (top view with notch at top):

    1  OE1      VCC   14
    2  A1       OE4   13
    3  Y1        A4   12
    4  OE2       Y4   11
    5  A2       OE3   10
    6  Y2        A3    9
    7  GND       Y3    8

The underside is mirrored. Always locate the notch/dot on the actual IC; do not count pins from an arbitrary edge.

### Socket-by-socket connections

| Pin | AHCT #1 | AHCT #2 |
|---:|---|---|
| 1 | GND | GND |
| 2 | GPIO4 | GPIO8 |
| 3 | U1 CK | U4 CK |
| 4 | GND | GND |
| 5 | GPIO5 | GPIO9 |
| 6 | U1 DA | U4 DA |
| 7 | GND | GND |
| 8 | U2 CK | Leave open |
| 9 | GPIO10 | GND (unused input) |
| 10 | GND | 5 V (disable unused channel) |
| 11 | U2 DA | Leave open |
| 12 | GPIO11 | GND (unused input) |
| 13 | GND | 5 V (disable unused channel) |
| 14 | Regulated 5 V | Regulated 5 V |

One 100 nF capacitor between pins 14 and 7 of **each** socket, close to the IC. Connect the two ground nets and verified regulated 5 V rails. Used OE inputs go low; unused channels on #2 are disabled with defined inputs. This unused-channel arrangement is a recommended cleanup, not a guarantee that the historical prototype used the same unused-channel wiring.

Before inserting the ICs, use continuity mode with all power disconnected to check every connection, no short between 5 V and GND, and no shorts between adjacent signal wires. Then independently bench-test the buffer with one verified supply and common ground. Under static high and low commands, verify 3.3 V/0 V inputs and approximately 5 V/0 V outputs against the same ground. Static voltages alone do not prove valid serial timing.

## 4. Identify the original display PCB and isolate its six lines

Keep power disconnected and locate each actual driver pin by the manufacturer's orientation mark. Final static tests on U2 established pin 8 as CK and pin 7 as DA on this board; the historical continuity/wiring records use that same signal convention for U1 and U4. Verify each driver independently. Identify the two series paths for each driver, verify continuity to the driver, then isolate the original controller from each path before attaching the new driver-side signal.

### U1: R37 / R1 area

The recorded final continuity identification was **R37 → U1 pin 7 (DA)** and **R1 → U1 pin 8 (CK)**. Individual pad positions are not independently verified. Verify the driver-side end of both paths yourself before any cut or removal. Do not attach to the MCU side.

### U2: resistor group near R12

The recorded mapping was **U2 pin 7 (DA) → R12 path**; the adjacent resistor path was subsequently identified by continuity to **U2 pin 8 (CK)**. The exact second designator is not confirmed by the available records. The original red ellipse only identifies the general work area; it is not an instruction to solder both highlighted spots. The center display initially failed despite apparently valid static voltage, then worked using synchronized firmware transport.

### U4: R78 / R77 area

The recorded final continuity mapping was **R78 → U4 pin 7 (DA)**, **R77 → U4 pin 8 (CK)**. Resistor labels and placement can differ by PCB revision. Identify the driver-side terminal by continuity on your PCB; do not infer it from the physical position alone.

### Isolation and connection checks

| Original driver | CK path (driver-side) | DA path (driver-side) | Buffer output CK / DA |
|---|---|---|---|
| U1 | Pin 8, R1 region | Pin 7, R37 region | #1 pin 3 / pin 6 |
| U2 | Pin 8, adjacent verified R12-area path | Pin 7, R12 path | #1 pin 8 / pin 11 |
| U4 | Pin 8, R77 path | Pin 7, R78 path | #2 pin 3 / pin 6 |

Record measurements before removing any series resistor: confirm each terminal's relationship to the driver and original controller, measure resistance across the component, confirm neither net is shorted to its neighbor or power. If using the continuity setting, note that a path through a resistor may not beep; use resistance mode as appropriate. After isolation, measure between the original controller and intended driver-side nodes to verify the driven paths are no longer directly connected. Check that the new connections reach the driver pins and do not short each other. If the board differs, stop and remap; do not guess.

Do not use the original P1 CK/DA pads as substitutes for the six independently mapped driver inputs. Firmware synchronizes six GPIO outputs in software; **do not physically tie them together.**

## 5. Final assembly and functional tests

- Connect the clock and ESP32/buffer grounds and supply only according to a separately verified power design. The historical prototype measured about 5.1 V at a selected rail, but the adapter's total current budget under Wi-Fi and maximum LED load was not measured. Do not use that voltage measurement as a current capacity guarantee. Do not connect the USB 5 V supply in parallel with the clock adapter. Disconnect all power before reconfiguring wires.
- Confirm all six driver-side wires map to the correct buffer outputs; ensure no wires can contact adjacent conductors or be pinched.
- Power up with current monitoring and check excessive heat, resets and visible flicker; disconnect immediately if abnormal.
- On the local dashboard, test all on, corners + center, vertical line, clock, weather and configured ETA. All three sections should respond. Verify brightness and blinking colon.
- If one section is missing, check static high/low at the ESP32, AHCT input, AHCT output and actual driver pins. Then use a logic analyser at safely accessible test points to check timing. Do not force hooks onto tiny adjacent chip legs.

## Release status
The recorded hardware observations document one private prototype, not a separate public firmware installation. Individual solder points, undocumented PCB revisions, power capacity, exact U2 second resistor and the public firmware hardware test remain release gates. The original working clock should not be opened, erased or reflashed solely for release testing.

References for component verification: Texas Instruments SN74AHCT125 datasheet (pin configuration and electrical characteristics), ESP32-S3 board-specific electrical documentation. See the repository hardware and licence notices for provenance and limitations. Private photographs are not included.
