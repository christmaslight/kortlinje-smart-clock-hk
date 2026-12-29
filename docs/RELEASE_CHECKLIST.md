# Experimental RC1 publication checklist

The original working prototype is not the sanitised public build. The creator elected not to reflash the working clock or recruit testers. Community modifications are voluntary, at the builder's own risk. These decisions do not certify hardware or waive privacy/licence gates.

## Publication gates
- [x] Public credit: San Ngan Photography; MIT for original software contributions.
- [x] Only two approved prototype photo crops; CAD-free functional diagrams and textual guide. Extra PCB/weather photographs excluded from this clean local snapshot.
- [x] Targeted local privacy scan and documented blank Wi-Fi/route defaults; device passwords generated separately.
- [x] ESP32-S3 compile with Arduino core 3.3.12, 16 MB flash, 8 MB OPI PSRAM, original partition: 8.19% headroom (minimum 8%).
- [x] Existing source, desktop tests and binary SHA-256 validation documented.
- [x] Bilingual risk notice and limitations: Citybus only (no KMB); original buttons, beeper, indoor sensor not integrated.
- [x] Verify the initial clean remote snapshot with no excluded images, private commit history, or personal author/committer email. Existing private review repository contains excluded images in history and must not be made public as-is.
- [x] Record and match exact platform, SDK, compiler and esptool package hashes; record SDK version manifest, application archive references, standard licence texts and rebuild instructions. See [binary provenance](BINARY_PROVENANCE.md).
- [x] Compile licence notices, exact pinned library-source archive, relink instructions, bootloader and radio-source evidence, and vendored runtime dependency notices. See BINARY_PROVENANCE.md and RELINK.md; an independent legal opinion and changed-library rebuild are not claimed.
- [x] Include data attribution and non-commercial free API conditions in the companion dashboard, documentation and notice bundle.
- [ ] Check remote source, release archives, installer, links, and issue form, then obtain final approval of visibility change.

## Physical verification (not claimed for RC1)
- [ ] Standalone clean flash, Web Serial, first provisioning, unique passwords, reboot persistence and USB recovery.
- [ ] Real TLS, Citybus ETA, weather API responses, stale data, display patterns, brightness and animations.
- [ ] Hardware/PCB revision, solder-pad verification, peak current, thermal and power design.
- [ ] Authenticated OTA on an independent device, unauthorized/malformed update rejection.

Do not describe RC1 as stable, device-tested or plug-and-play. Hardware checks remain pending; no active tester recruitment. Optional future work: original buttons and beeper integration.
