# RC1 binary provenance and rebuild

**Release candidate:** v1.0.0-rc.1. The public candidate has been recompiled with dashboard data-provider and library attribution; no display or hardware function changes. This record documents technical evidence rather than a legal opinion.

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

## Included notices and source access

See [library relinking](RELINK.md), [third-party notices](../THIRD_PARTY_NOTICES.md), and the files in firmware-licences/. The release provides the original project source and a separate exact linked Arduino source archive (420 verified files from the installed package). The upstream full package and SDK source are identified by revision and hashes. Radio archive blobs match the exact vendor submodules. All 32 identified bootloader source paths were checked at the recorded ESP-IDF revision and carry Apache-2.0 notices. The three managed SDK components, HTTP parser, compiler runtime, and BSD/MIT/non-Apache header notices are documented.

A full SBOM, independent legal review, changed-library rebuild, independent physical flash and direct live API verification on the clock have not been performed. The original firmware was compiled from source and is experimental. The upstream installer distribution is unmodified; version-lock evidence and notice files are included. Exact reproducibility of the vendor's JS build is not claimed. No personal clock test or further feature changes are planned for RC1.

See [publication audit](PUBLICATION_AUDIT.md) for the recorded privacy and packaging evidence.
