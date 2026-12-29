# Review candidate verification

**Version:** 1.0.0-rc.1. Creator credit: San Ngan Photography.

- Actual Arduino CLI 1.6.1 compile using ESP32 Arduino core 3.3.12 succeeded.
- Target ESP32-S3, flash 16 MB DIO 80 MHz, OPI PSRAM; original dual OTA app partition layout.
- Program storage: **1,203,311 / 1,310,720 bytes (91.81% used, 8.19% headroom)**. Passes the minimum 8% free-space gate, below the 10% target.
- Global variables: 52,828 / 327,680 bytes.
- All desktop C++ regression tests pass (HOST_TEST_RESULTS.txt). These are native tests with mocked Arduino networking, flash and hardware; they cannot establish physical behavior or TLS interoperability.
- The 16 MB first-flash image contains the exact compiled bootloader at 0x0, partition table at 0x8000 and app at 0x10000. The OTA-only app is 1,203,456 bytes. ESP32-S3 app image header, checksum and validation hash were verified using esptool 5.3.1. SHA-256 checksums provided separately with binaries.
- Source and compiled binaries underwent a targeted private-marker scan: no known personal stop/route identifiers, specific household weather location, legacy AP password, private OTA header reference, personal file paths or device MAC. The deliberately public creator credit is present. No private firmware or device dump was used for binary generation. This is a targeted scan, not proof against all possible identifying metadata.
- Animation header, synchronized transport functions and normal refresh gate are identical to the working private edition. The public candidate deliberately compacts diagnostic UI and removes access to research-only raw mapper/static bus actions and the per-row ETA trace; normal physical patterns, previews and live endpoint counters are retained.

## GitHub Actions release artifact

The public release uses the independently successful GitHub Actions run 52472676343 (source commit 180d693ff8731b81fac99593185076aad3133921). It compiled the same firmware with 1,203,215 / 1,310,720 bytes (8.20% headroom); its OTA image is 1,203,360 bytes. The slightly different binary hashes reflect a separate build environment. Its exact two image hashes are checked by the release packaging script; host tests and CI TLS check passed. The local build values above document the separate local review. Neither build was flashed.

**Still pending:** physical first-flash and provisioning on independent hardware, real browser login/OTA/invalid-request tests, direct live provider TLS (the execution network intercepts TLS), bus/weather API responses, current/power/thermal and display regression, exact PCB solder-pad verification, independent review of the documented upstream provenance and redistributed dependency notices. Outbound TLS fails closed if a trust root is missing. Local dashboard uses HTTP on trusted networks only. Do not call this a stable release until the acceptance checklist passes. No physical clock was flashed for this release.

## Hardware feature limitations

Citybus is the only supported bus data operator; KMB and other operators are not supported. Original physical buttons and original beeper/buzzer are not wired to or driven by the ESP32. There is no ESP32-controlled audible alarm or physical snooze/mode control. The original alarm may still sound independently through the original controller. Original indoor sensor data is not integrated.

The creator does not plan to reflash their working clock to validate RC1. No active beta-test recruitment is planned. Any future community feedback is voluntary and does not establish stable status without acceptance evidence.

## Documentation and browser installer revision

The revised firmware differs from the original private review candidate only in displayed data-source and library attribution. The compiled binaries were regenerated and validated. Static HTTP serving verified all installer assets and the merged binary hash. Node smoke tests passed for the two acknowledgement checks, SHA-256 verification, corrupt checksum rejection, unsupported-browser handling and simulated USB setup-code read/clear. These tests did not launch a real browser; the execution environment's Chromium binary was unavailable. A separate Playwright smoke-test script is included for use where Chromium is installed. Neither Web Serial installation nor original clock hardware has been physically tested with this public build. Physical Web Serial installation remains unverified.

The installer browser downloads and verifies the actual 16 MB USB image against the included SHA-256 before enabling its control. The first-use recovery page blocks network connections and contains no third-party scripts. Vendored ESP Web Tools and dependency license reference files are included; Exact package-lock and identifiable bundled versions are documented; the included notices cover the identified and declared runtime dependencies. A bit-for-bit upstream JS rebuild has not been independently performed.
