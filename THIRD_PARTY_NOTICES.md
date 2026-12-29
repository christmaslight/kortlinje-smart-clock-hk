# Attribution and licence scope

The MIT licence applies only to original contributions owned by San Ngan Photography. Third-party code and content remain under their respective terms. This is a review candidate, not clearance to redistribute any material for which rights have not been established.

- Reverse engineering: VIPnytt/Kortlinje wiki and RevSpace discussion (see README). Before publication, compare any borrowed implementation or mapping with its upstream licence and retain required notices. Linking to a reference is not a licence grant.
- Firmware toolchain and linked libraries: [Arduino-ESP32 3.3.12](https://github.com/espressif/arduino-esp32/tree/3.3.12) (core LGPL-2.1 or later; component licences differ); [ESP-IDF v5.5.5](https://github.com/espressif/esp-idf/tree/v5.5.5) and their component licences. The generated images statically link SDK components. Provide the applicable full notices and satisfy corresponding-source and relinking obligations before public binary redistribution; the project source and pinned build recipe alone do not constitute verification of compliance.
- ESP Web Tools 10.5.2 (https://github.com/esphome/esp-web-tools), Apache-2.0. The unmodified packaged web distribution is locally hosted under web/vendor/esp-web-tools; its licence and dependency notices are provided there. Review the upstream distribution's exact bundled dependencies before public distribution.
- Public root certificates: see docs/CA_ROOTS.md. They are not private credentials.
- Data sources: [Citybus Limited and DATA.GOV.HK](https://data.gov.hk/en-data/dataset/ctb-eta-transport-realtime-eta), [Hong Kong Observatory](https://www.hko.gov.hk/en/abouthko/opendata_intro.htm) and the Hong Kong SAR Government. Data ownership remains with the respective providers; follow [DATA.GOV.HK terms](https://data.gov.hk/en/terms-and-conditions). [Open-Meteo](https://open-meteo.com/) regional forecast data under CC BY 4.0; [free API terms](https://open-meteo.com/en/terms) limit service to non-commercial use and rate limits. No provider trademarks imply endorsement.
- IKEA and KORTLINJE identify compatible hardware only. No claim of ownership or affiliation.

The creator name is intentionally public. Do not include personal contact details, original device configuration, private commit history or raw hardware logs in this project.

The [binary provenance and rebuild record](docs/BINARY_PROVENANCE.md) contains exact package hashes, SDK version manifest, standard licence texts and the remaining redistribution questions. These are review materials, not a completed legal clearance.
