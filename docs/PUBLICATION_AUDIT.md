# RC1 public release review, 29 December 2026

## Privacy review

The repository was prepared from a clean source snapshot without the personal firmware history. The initial two Git commits used GitHub no-reply or service email addresses. Release assets were independently checked against their local SHA-256 digests. The creator credit is intentional; the factory defaults do not contain household credentials, routes or a personal weather location.

## Data attribution revision

Official terms reviewed:
- https://data.gov.hk/en/terms-and-conditions (source and government/provider ownership acknowledgements).
- https://data.gov.hk/en-data/dataset/ctb-eta-transport-realtime-eta
- https://www.hko.gov.hk/en/abouthko/opendata_intro.htm
- https://open-meteo.com/en/terms (non-commercial free API and limits).
- https://open-meteo.com/en/licence (CC BY 4.0, attribution link beside displayed data, identify transformations).

Added visible source links near the matrix preview on Home, /preview, /preview/bus, /preview/weather and /live. Added data-source text to /live.json. Open-Meteo rain probability is derived from the source data. The physical LED matrix has no hyperlink capability; attribution is shown in its companion UI. No changes to display transport or wiring. All desktop tests pass. Local compilation: 1,203,311 / 1,310,720 bytes, 8.19% headroom; global variables 52,828 bytes. No physical-device flash. 

## Upstream notices

The following exact-revision licences were retrieved and added:
- Arduino-ESP32 e7c1e8cd4 (LGPL 2.1) and ESP-IDF b774170ff46 (Apache 2.0).
- ESP-IDF exact submodules: esp32-wifi-lib 22bb3517b08760ed43b889013f8a122db0d46da0; esp-phy-lib 59c1234e929212aec0fdda75769b759951235536; esp32c3-bt-lib 0a08c4b32f3666003080b662a1a61794da24ff0f; esp-coex-lib 79e618f033e926d134decc6d95bb1b1850bd032c (all Apache 2.0).
- Git blob hashes for installed radio libraries exactly match the corresponding upstream blobs: libcore.a, libespnow.a, libmesh.a, libnet80211.a, libpp.a, libsmartconfig.a, libbtbb.a, libphy.a, libbtdm_app.a, libcoexist.a.
- Exact components: esp-lwip fd432e4ee2cfb7f7f1c7eb7227e0173412e7b84e, mbedtls 9d669eadb1955d348986b9280156710aaaadf79f, protobuf-c abc67a11c6db271bedbb9f58be85d6f4e2ea8389, cJSON b2890c8d76bbb64e710585ebc0a917196b9c67e7, esp-nimble 685675c0128deafdd201c9eb82e61d227364646c.
- GCC runtime exception, GPL v3 and Newlib copyright terms from the installed exact Xtensa distribution; libb64 from the installed core.
- VIPnytt/Kortlinje MIT licence, with original credit retained. The MIT licence is retained for the reference mapping, not a blanket licence for other forum material.
- ESP Web Tools 10.5.2 upstream lockfile blob ec00a5b0c4375f6fb2c405286dbb05bb363d282e. Bundled JS directly confirms lit-html 3.3.0, lit-element 4.2.0, reactive-element 2.1.0. These exact licences plus esptool-js 0.7.0 and ssr-dom-shim 1.2.0 root licence were added. Older declared-range notices retained conservatively.
- An Arduino linked-source archive made from the exact installed core package contains 420 source/build-metadata files, original source notice text, and no configured-device data or development-tool credentials. It is not a certification of complete corresponding-source obligations. SHA-256: 6f4269a8a48822a6b5148ce8e8d18e3f82387b1116846ebba98396daeb0fb16f.

## Final local candidate checks

The updated application archive inventory remains identical (76 names). All 32 source paths identified in the vendor bootloader DWARF matched exact ESP-IDF revision headers with Apache-2.0 notices. The HTTP parser notice was copied from the installed header. Exact managed-component version locations, installed SDK SPDX and non-Apache header notices were collected. The 420 linked Arduino source files matched the installed pinned package byte-for-byte, with a documented isolated rebuild and relink procedure. The vendor JS files have SHA-256 inventories and upstream lockfile/identifiable version evidence. The data-provider and library attribution are now included in the dashboard; compile and desktop tests passed. A changed-library rebuild, complete independent SBOM/legal review, actual Web Serial flash and physical acceptance testing have not been performed.

Final upload hashes and Git metadata are checked separately before publication. This document is technical provenance, not a warranty or legal opinion.

The independently compiled GitHub Actions candidate (run 52472676343) is the selected release artifact. The local review assertions and test results are distinguished from this CI build in VERIFICATION.md. The release packaging script pins the two CI binary hashes and reproduces the exact linked-source archive from the verified upstream package using the per-file manifest.
