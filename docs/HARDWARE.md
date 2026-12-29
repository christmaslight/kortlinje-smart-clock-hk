# Hardware overview

Target: KORTLINJE LED clock hardware with three VK1640 drivers, compatible ESP32-S3 development board (16 MB flash, 8 MB OPI PSRAM), two DIP-14 74AHCT125 buffers, two 100 nF ceramic decoupling capacitors, perfboard and insulated wires. Multimeter and soldering tools are needed; logic analyser helpful.

This is a functional wiring map, not a photo-verified soldering tutorial. PCB revisions and resistor designators may differ. **Do not cut or solder pads by position alone.** Confirm driver pins and trace isolation with all power disconnected. Isolate original MCU outputs before driving the display externally; never let two outputs drive the same net.

| Driver | Signal | ESP32 GPIO | 74AHCT125 input → output |
|---|---|---|---|
| U1 | CK | 4 | #1 pin 2 → 3 |
| U1 | DA | 5 | #1 pin 5 → 6 |
| U2 | CK | 10 | #1 pin 9 → 8 |
| U2 | DA | 11 | #1 pin 12 → 11 |
| U4 | CK | 8 | #2 pin 2 → 3 |
| U4 | DA | 9 | #2 pin 5 → 6 |

Each AHCT125: pin 14 → confirmed regulated 5 V, pin 7 → common GND; 100 nF between pins 14 and 7 close to chip. Active-low OE to GND on used channels (#1 pins 1,4,10,13; #2 pins 1,4). On #2 unused channels, tie inputs pins 9,12 to a defined level and disable outputs with OE pins 10,13 to 5 V; outputs 8,11 unconnected. Count DIP pins from the dot/notch viewed from above; pin order mirrors underneath. Check the actual manufacturer's datasheet. Do not connect 5 V logic outputs directly to ESP32 GPIO.

## Scope of this version
**Bus data is Citybus only; KMB and other operators are not supported.**

**Not supported in this version:** The original physical buttons and beeper/buzzer are not wired to or controlled by the ESP32. There is no ESP32-controlled audible alarm, snooze button or physical mode switching. Use the local web dashboard instead. The original controller and its beeper may remain connected to each other, so its original alarm or power-on beep may still sound independently. The original indoor temperature/humidity sensor is not integrated; diagnostic sensor readings are mock data.

## Safety and verification
**Experimental DIY project — proceed at your own risk.** This modification involves opening the enclosure, soldering and altering the original low-voltage electronics. It is not a plug-and-play kit or an independently validated hardware design. It may permanently damage the clock or affect its warranty. Verify your own PCB revision, wiring, isolation and power supply before proceeding; stop if you cannot do so safely. Never modify the mains adapter. This project is not affiliated with IKEA.
- Work on the disconnected low-voltage PCB, never alter the mains adapter.
- Do not assume the stock adapter or any PCB pad can supply the ESP32. Confirm regulated supply, polarity, capacity and common ground under peak display load. Never tie USB power to another supply without verified isolation.
- Check no shorts, correct power rails, continuity and each level-shifted signal before connecting driver inputs.
- Insulate and secure wires, avoid strain on solder pads. Power off on unusual heat, smell or instability.
- Board-specific photo-annotated soldering and measured power design remain release deliverables. Beginners should not perform irreversible cuts using this overview alone.
