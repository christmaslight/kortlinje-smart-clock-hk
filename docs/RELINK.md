# Firmware source and library relinking

The firmware statically links Arduino-ESP32 (LGPL-2.1-or-later) and other SDK components with separate licences. Original project source is MIT. See [third-party notices](../THIRD_PARTY_NOTICES.md) and [binary provenance](BINARY_PROVENANCE.md).

Download the release's **arduino-esp32-3.3.12-linked-source.zip** from the same release as the binary. It contains the exact installed Arduino core and libraries used for the ESP32-S3 build, with original notices and build metadata (420 byte-for-byte matched files). The complete official board-manager package, source revision and SDK archives are identified in [build inputs](firmware-licences/build-inputs.json). The project source and corresponding build scripts are available as the tagged GitHub source archive. No anti-modification restriction is imposed by this project; the LGPL permissions to modify the library and reverse-engineer for debugging such modifications are respected.

## Rebuild or relink with a modified Arduino library

1. Set up a separate Arduino CLI configuration/data directory so your primary IDE installation remains untouched. Add the official Espressif board-manager index and install the pinned package as described in [binary provenance](BINARY_PROVENANCE.md).
2. Extract the linked-source archive. Its arduino-esp32-3.3.12/ directory contains the same relative paths as the pinned installed Arduino core at packages/esp32/hardware/esp32/3.3.12/. An unmodified install already contains these source files. To use a modified library, overlay the modified source file(s) into the matching paths in the isolated installation. Preserve applicable original notices and licences.
3. Obtain the tagged project source, then run bash scripts/build_firmware.sh using that isolated CLI installation. This compiles the original application source against the installed (or modified) library and exports new images. It does not flash a device.
4. For SDK rebuilds, obtain the recorded ESP-IDF and lib-builder revisions, recursively retrieve their pinned submodules and managed components listed in the SDK manifest, and rebuild with the recorded target/configuration and toolchain. The proprietary-in-source-form radio archives are identified by the vendor repository and Git blob hashes in the accompanying audit; the vendor licences apply.
5. Run the desktop tests and independently review any new binary before flashing. A locally rebuilt binary need not be byte-identical to the release because paths, timestamps and compiler metadata may differ.

The original firmware build/host tests passed; a changed-library rebuild and physical installation were not independently exercised. The project does not claim certification or legal advice.
