# Browser installer and GitHub Pages hosting

**[Open the hosted RC1 USB installer](https://christmaslight.github.io/kortlinje-smart-clock-hk/)** from desktop Chrome or Edge. The hosted installer uses the verified RC1 release image. The ZIP remains a local fallback.

This candidate includes a static, bilingual installer using an unmodified, locally served ESP Web Tools 10.5.2 web distribution. No CDN is needed. It deliberately supports the desktop Web Serial path in Chrome/Edge, not arbitrary phones or browsers. USB first-flash only; the manifest erases all device data on new installation. It cannot detect the exact flash/PSRAM board variant. The separate setup page sends SHOW CODES at 115200 baud and displays the matching response in page memory only. No analytics or third-party scripts on the setup page.

## Build the static distribution
After verifying firmware binaries, run:
    python3 scripts/package_web_installer.py

The script checks SHA-256, image length and exact manifest offsets, then copies the static site plus the merged image and checksum file to web-dist/. It intentionally omits the OTA binary. From the repository:
    python3 -m http.server 8000 --bind 127.0.0.1 --directory web-dist
Open http://localhost:8000 in Chrome or Edge. Do not double-click index.html.

## Release download and hosting

The browser installer ZIP is available from the project's [GitHub release](https://github.com/christmaslight/kortlinje-smart-clock-hk/releases/tag/v1.0.0-rc.1). Extract it, run the local web-server command above from the extracted directory (omit the web-dist/ suffix), and connect on a desktop Chrome or Edge browser. The static ZIP remains a fallback if hosted Pages is unavailable.

Maintainers: publish only the reviewed ZIP contents over HTTPS. Verify its release digest, manifest and binary checksum before deployment; no configuration dumps or personal credentials are included. The browser installer is experimental and has not completed physical Web Serial testing.

**Scope:** Citybus only, no KMB; no ESP32 control of the original buttons or beeper; no real indoor-sensor readings. This public build has not been flashed to hardware. Proceed only if you can verify the hardware safely.
