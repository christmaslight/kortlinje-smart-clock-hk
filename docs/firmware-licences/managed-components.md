# Managed components referenced by the application link map

The exact installed SDK manifest identifies the following versions. Espressif's component registry provides their version-specific source archives; the installed headers expose Apache-2.0 SPDX notices, gathered in installed-sdk-spdx-notices.txt. The full Apache 2.0 text is included.

- mDNS 1.13.1: https://components.espressif.com/components/espressif/mdns/versions/1.13.1/readme
- Network provisioning 1.0.2: https://components.espressif.com/components/espressif/network_provisioning/versions/1.0.2/readme?language=en
- ESP Diagnostics 1.3.4: https://components.espressif.com/components/espressif/esp_diagnostics/versions/1.3.4/readme

The entire SDK manifest also lists components which need not be present in the executable. The application archive-inclusion inventory is not a claim that every component in the SDK is linked, nor that all archive members survive section garbage collection.

The HTTP parser's MIT notice has been extracted verbatim from its header in the exact installed SDK. Bootloader source references and exact upstream SPDX notices are recorded separately. The 8 KiB boot_app0.bin is the vendor OTA selection-data image (not executable firmware); it exactly matches the pinned Arduino package's tools/partitions/boot_app0.bin, SHA-256 f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0.
