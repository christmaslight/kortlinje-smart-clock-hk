# RC1 binary provenance and rebuild

**Release candidate:** v1.0.0-rc.1. No changes to firmware source, bootloader or packaged binaries during this documentation pass. This is a private review record; it is not a completed redistribution opinion.

## Verified inputs

- Arduino CLI 1.6.1, ESP32 platform 3.3.12, ESP32-S3 with 16 MB flash and 8 MB OPI PSRAM.
- The four exact installed distribution archives (Arduino core, ESP32-S3 SDK, Xtensa toolchain and esptool) match the SHA-256 checksums in Espressif's Arduino package index. See [build-inputs.json](firmware-licences/build-inputs.json) for full URLs and checksums.
- The installed SDK identifies ESP-IDF v5.5.5 commit prefix `b774170ff46`, library builder `6671d0b`, and Arduino `e7c1e8cd4`. See [SDK version manifest](firmware-licences/esp32s3-sdk-versions.txt). These are the SDK's reported build revisions, distinct from the board-manager release tag.
- Application linker-map archive references: [inventory](firmware-licences/app-archive-inventory.txt). That inventory is not a complete SBOM, and does not identify all bootloader or component licences.
- Full standard [LGPL-2.1](firmware-licences/LGPL-2.1.txt), [GPL-2.0](firmware-licences/GPL-2.txt) and [Apache-2.0](firmware-licences/Apache-2.0.txt) texts are included for review. These texts do not replace component-specific copyright notices.

## Matching upstream source locations

- Arduino platform version: https://github.com/espressif/arduino-esp32/tree/3.3.12
- SDK-reported Arduino revision: https://github.com/espressif/arduino-esp32/tree/e7c1e8cd4
- ESP-IDF: https://github.com/espressif/esp-idf/tree/v5.5.5 (obtain recursively, including matching submodules).
- ESP Arduino library builder revision: https://github.com/espressif/esp32-arduino-lib-builder/tree/6671d0b
- Toolchain source: https://github.com/espressif/crosstool-NG/tree/esp-14.2.0_20260121

The original project code is MIT. The linked Arduino core package declares LGPL-2.1-or-later. For distribution of statically linked binaries, the applicable library source, copyright notices, and a means to rebuild/relink must be made available as required by the applicable licence. Identified version links and the rebuild recipe are useful evidence, not a claim that all corresponding-source or notice requirements are satisfied.

## Rebuild without using the existing clock or user credentials

Use an isolated Arduino CLI installation. Install the pinned ESP32 platform from the official Arduino package index:

    arduino-cli config init
    arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
    arduino-cli core update-index
    arduino-cli core install esp32:esp32@3.3.12
    bash scripts/build_firmware.sh

To experiment with library changes, use a separate Arduino CLI data directory and modify the matching installed open-source library source, then rebuild the application with the same board selection. Retain the original licence notices. This recipe is for compilation, **not flashing**. The exact output hashes may vary if host toolchain or build metadata differs.

The public RC1 application/first-flash binaries have not been tested on a physical ESP32. Previous private prototype hardware tests do not validate RC1. See [verification](VERIFICATION.md).

## Outstanding before public binary distribution

1. Confirm exact corresponding source for linked Arduino core and SDK components, and full applicable component-specific licences/notices including prebuilt Wi-Fi/PHY components and bootloader. The installed archives contain inputs, not complete notice evidence. A pinned build alone is not final clearance.
2. Verify source provenance of lookup/mapping work and retain the notices required by VIPnytt/Kortlinje or other upstream material where reused.
3. Check exact ESP Web Tools bundled-dependency provenance against the accompanying licence files. No CDN or alternate installer host is introduced.
4. Verify actual data-provider attribution, restrictions and use terms in distributed materials and device UI.
5. Recheck private-to-public repository history and downloaded release assets before making them public.

Do not publicly distribute the binaries until these issues are resolved. No further firmware feature changes or personal clock tests are requested; hardware risk remains explicitly documented.
