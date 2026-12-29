# Flash and first setup

> **Experimental DIY project — proceed at your own risk.** This modification involves opening the enclosure, soldering and altering the original low-voltage electronics. It is not a plug-and-play kit or an independently validated hardware design. It may permanently damage the clock or affect its warranty. Verify your own PCB revision, wiring, isolation and power supply before proceeding; stop if you cannot do so safely. Never modify the mains adapter. This project is not affiliated with IKEA.

**Bus data is Citybus only; KMB and other operators are not supported.**

**Not supported in this version:** The original physical buttons and beeper/buzzer are not wired to or controlled by the ESP32. There is no ESP32-controlled audible alarm, snooze button or physical mode switching. Use the local web dashboard instead. The original controller and its beeper may remain connected to each other, so its original alarm or power-on beep may still sound independently. The original indoor temperature/humidity sensor is not integrated; diagnostic sensor readings are mock data.

## Browser USB installer (beginner option)

Use the separate [static installer](WEB_INSTALLER.md) on desktop Chrome or Edge over HTTPS or localhost. No Arduino IDE is needed. Check board specifications and disconnect all clock wiring and alternate power; confirm the full erase. After the USB installation, close the installer dialog and use the first-time setup page to read your private, generated device codes. The independent hardware test is still pending.

## First installation (command-line alternative)
**Review candidate, not a tested stable release.** Target: ESP32-S3 with 16 MB flash, 8 MB OPI PSRAM. Confirm your actual board. Firmware is for the retrofit ESP32, not the original IKEA chip.

1. Disconnect the IKEA adapter and any batteries. Keep the clock power and signal wiring disconnected while flashing the ESP32 through its own USB port. Never connect two 5 V supplies without verified isolation.
2. Obtain the PUBLIC first-flash binary and its SHA-256 checksum. The file ending in -first-flash.bin includes the bootloader, partition data and app; the -ota.bin contains only the application. Do not interchange them.
3. A cross-platform beginner USB method uses Python and esptool 5.3.1. In Terminal (Mac/Linux):

    python3 -m venv .venv
    source .venv/bin/activate
    python -m pip install esptool==5.3.1
    python -m serial.tools.list_ports

On Windows use the virtual environment's Scripts activation command and your actual COM port. Close Serial Monitor before flashing. Replace PORT with the actual ESP32 serial port. Compare the hash from SHA256SUMS.txt (Mac: shasum -a 256 FILE).

    python -m esptool --chip esp32s3 --port PORT --baud 115200 flash-id

Confirm the device and flash size. **The following erase command permanently removes existing firmware and settings from the selected ESP32.** Back up privately first if needed. A clean erase is necessary when migrating from a configured device; never share its flash dump.

    python -m esptool --chip esp32s3 --port PORT --baud 115200 erase-flash
    python -m esptool --chip esp32s3 --port PORT --baud 115200 write-flash 0x0 kortlinje-1.0.0-rc.1-first-flash.bin

If connection fails, check the USB data cable, close serial tools and follow your ESP32 board-specific BOOT/RESET instructions. Do not guess offsets or flash mode.

## Enter your own settings
1. Open USB Serial Monitor at 115200 baud on the board's UART serial port. Reset if necessary. Set line ending to Newline or Both NL & CR.
2. Type SHOW CODES and send. Two independent device passwords are shown. Save them privately; do not share or screenshot. This command is a physical USB recovery mechanism.
3. Join IKEA-Clock-Setup using the setup Wi-Fi password. Open http://192.168.4.1 (or the setup address reported on serial). Authenticate with username admin and the separate web password.
4. Under Settings enter your own home Wi-Fi SSID and password, then Save & restart. Rejoin your home network. Open http://ikea-clock.local (or the LAN IP reported by the device) and use the same admin credentials.
5. Configure Citybus in Schedule only if desired. The clock starts without bus routes and with commute disabled.

## OTA and recovery
On an existing PUBLIC edition, open Tools > Firmware update and upload the verified **OTA application image**, never the merged image. For an installation migrated from a personalized edition, use a clean USB install instead. If settings must be reset, repeat the USB erase and first-flash procedure. Never expose the dashboard or firmware update page to the internet.
