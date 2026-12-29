# KORTLINJE Smart Clock
Created by **San Ngan Photography**.

[繁體中文（香港）](README.zh-HK.md)

A Wi-Fi-enabled retrofit for the IKEA KORTLINJE LED clock, built around an ESP32-S3. Version 1.0.0-rc.1 is the first Hong Kong-focused experimental pre-release. The original prototype works; this sanitised public build has compiled and passed desktop tests, but has never been flashed to a physical device.

> **Experimental DIY project — proceed at your own risk.** This modification involves opening the enclosure, soldering and altering the original low-voltage electronics. It is not a plug-and-play kit or an independently validated hardware design. It may permanently damage the clock or affect its warranty. Verify your own PCB revision, wiring, isolation and power supply before proceeding; stop if you cannot do so safely. Never modify the mains adapter. This project is not affiliated with IKEA.

![Finished KORTLINJE clock showing local time](docs/photos/clock-mode.jpg)

*Working original prototype, photographed by San Ngan Photography. This is not independent testing of the public release candidate.*

## How the retrofit works (Cantonese)

<details>
<summary>View the two project overview infographics</summary>

![How the smart clock works](docs/01-how-it-works.png)

![Before and after the retrofit](docs/02-before-and-after.png)

</details>

[Six-signal wiring infographic (zh-HK)](docs/04-wiring-reference.png) is a functional reference, not a verified solder-pad locator.

Thanks to [VIPnytt](https://github.com/VIPnytt/Kortlinje) for sharing a previous KORTLINJE retrofit and LED mapping, and to CH23, Atoomnet, Juerd and other contributors in the [RevSpace discussion](https://forum.revspace.nl/t/ikea-kortlinje-klok-hacken/1129) for the teardown, pinout, driver datasheet and display mapping discussions. These are reference projects, not endorsements.

## Features
- Automatic HKT time synchronization, bold 12-hour display, AM/PM and blinking colon.
- Citybus ETA for up to three independently configured routes and stops, earliest arrival per route, optional morning schedule.
- Hong Kong Observatory weather, temperature and humidity, with regional rain probability from Open-Meteo.
- 50/50 weather-responsive and abstract daytime animations; calm dimmed night animations.
- Local web controls, editable brightness, diagnostics and authenticated OTA updates.
- No central account, remote-control service, analytics or telemetry.

![Ambient checkerboard pattern on the working clock](docs/photos/ambient-mode.jpg)

## Current limitations

**Citybus only:** Bus ETAs currently support Citybus routes and stop IDs. KMB, other operators and other regions are not supported.

**Not supported in this version:** The original physical buttons and beeper/buzzer are not wired to or controlled by the ESP32. There is no ESP32-controlled audible alarm, snooze button or physical mode switching. Use the local web dashboard instead. The original controller and its beeper may remain connected to each other, so its original alarm or power-on beep may still sound independently. The original indoor temperature/humidity sensor is not integrated; diagnostic sensor readings are mock data.

## Start here
[Printable A4 wiring reference (zh-HK)](docs/kortlinje-wiring-reference.zh-HK.pdf) · [Parts and tools budget with Taobao search terms (zh-HK)](docs/SHOPPING.zh-HK.md)

1. [Step-by-step hardware guide (experimental)](docs/visual-hardware/README.md) and [electrical overview](docs/HARDWARE.md)
2. [USB flashing and first setup](docs/INSTALL.md)
3. [Open the browser USB installer](https://christmaslight.github.io/kortlinje-smart-clock-hk/) (no Arduino IDE required) · [Installer guide](docs/WEB_INSTALLER.md)
4. [Configuration](docs/CONFIGURATION.md)
5. [Beginner troubleshooting (Cantonese)](docs/TROUBLESHOOTING.zh-HK.md)
6. [Security and privacy](docs/SECURITY.md)
7. [Pre-release checklist](docs/RELEASE_CHECKLIST.md)

Supported target: ESP32-S3 development board with 16 MB flash, 8 MB OPI PSRAM; two 74AHCT125 level shifters; prototype KORTLINJE hardware with three VK1640 LED drivers. PCB revisions and other board variants are not verified. A soldered hardware retrofit is necessary.

Download the experimental [release files](https://github.com/christmaslight/kortlinje-smart-clock-hk/releases/tag/v1.0.0-rc.1). The first-flash image and separate OTA image are not interchangeable. The browser installer ZIP includes a local-server fallback.

## Build
Install Arduino CLI and ESP32 Arduino core 3.3.12, then run:

    bash scripts/build_firmware.sh

This runs desktop tests, compiles the actual ESP32-S3 application and exports the merged USB first-flash image, separate OTA app image and SHA-256 checksums to dist/ only if the default 1,310,720-byte app partition retains at least 8% headroom (target 10%). It does not flash a real device. The GitHub Actions workflow builds manually reviewed candidate artifacts, not automatic releases.

## Optional roadmap

The RC1 firmware feature scope is frozen. Possible future work, not promised or scheduled:

- Integrate selected original physical buttons for mode switching, snooze and other local controls, subject to safe signal identification.
- Connect and control an audible alarm using the original beeper if its circuit can be safely verified.

Neither feature is implemented in RC1, and neither requires builders to make additional hardware changes today.

## Credits
- Project and firmware integration: San Ngan Photography.
- Reverse-engineering references: VIPnytt/Kortlinje wiki (https://github.com/VIPnytt/Kortlinje/wiki) and RevSpace KORTLINJE discussion (https://forum.revspace.nl/t/ikea-kortlinje-klok-hacken/1129). See the upstream MIT licence and attribution in THIRD_PARTY_NOTICES.md.
- Data: Citybus Limited and the Hong Kong SAR Government via DATA.GOV.HK; Hong Kong Observatory (HKSAR Government); Open-Meteo (regional forecast, CC BY 4.0 data). The free Open-Meteo API is for non-commercial use. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- IKEA and KORTLINJE are referenced solely to identify compatible hardware. Independent community project, not endorsed by IKEA.

**Release status:** Experimental pre-release only; this is not a stable or independently verified retrofit. No active tester recruitment. Voluntary, anonymised reports are welcome via GitHub Issues when the repository is public. Stable status requires independent hardware and acceptance-test evidence. Original contributions are licensed under MIT. Third-party components retain their own terms; see [LICENSE](LICENSE) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). The public build is experimental, not independently hardware-tested. No obligation to participate in testing.
