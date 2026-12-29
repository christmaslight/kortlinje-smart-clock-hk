# Browser installer and eventual GitHub Pages hosting

This candidate includes a static, bilingual installer using an unmodified, locally served ESP Web Tools 10.5.2 web distribution. No CDN is needed. It deliberately supports the desktop Web Serial path in Chrome/Edge, not arbitrary phones or browsers. USB first-flash only; the manifest erases all device data on new installation. It cannot detect the exact flash/PSRAM board variant. The separate setup page sends SHOW CODES at 115200 baud and displays the matching response in page memory only. No analytics or third-party scripts on the setup page.

## Build the static distribution
After verifying firmware binaries, run:
    python3 scripts/package_web_installer.py

The script checks SHA-256, image length and exact manifest offsets, then copies the static site plus the merged image and checksum file to web-dist/. It intentionally omits the OTA binary. From the repository:
    python3 -m http.server 8000 --bind 127.0.0.1 --directory web-dist
Open http://localhost:8000 in Chrome or Edge. Do not double-click index.html.

## Eventual publication (not yet authorized)
1. Complete the release checklist, including physical USB flash and setup, upstream attribution and hardware guide. Keep original private project history out of the new repository.
2. Create a fresh, initially private GitHub repository; use an approved public display name and GitHub noreply commit email. Confirm all assets and Git metadata have been reviewed for personal data.
3. Run the existing candidate build workflow, download verified binaries, and run the packaging script locally (or use its build workflow artifact). Publish only the reviewed release assets.
4. To host the installer, enable GitHub Pages and publish the contents of web-dist/ from a dedicated branch's root. This is a deliberate manual step after approval, not a push to the source repository's main branch. Ensure index.html, manifest.json, vendor/ and firmware/ are served together, over HTTPS, with the correct binary. Include the third-party notices. Check URL, manifest, checksum and first-time flash on an independent device.
5. Use the resulting HTTPS Pages address in the README only after publication. No real credentials, configured flash dumps, private photos or device logs belong in GitHub.

**Scope:** Citybus only, no KMB; no ESP32 control of the original buttons or beeper; no real indoor-sensor readings. This public build has not been flashed to hardware. Proceed only if you can verify the hardware safely.
