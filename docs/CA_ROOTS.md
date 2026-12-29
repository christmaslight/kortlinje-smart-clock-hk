# API certificate trust roots

Selected public roots from the system trust store. Live provider chains are not yet verified; the build environment has an intercepting HTTPS proxy. Run python3 scripts/check_api_tls.py on a direct network (also included in the CI workflow) and verify again on real ESP32 hardware. A provider using an unsupported trust root will be unavailable, never silently downgraded. Check the actual chains before release; update roots as needed and retain the flash size gate.

| Root | SHA-256 DER fingerprint |
|---|---|
| DigiCert_Global_Root_CA | 4348a0e9444c78cb265e058d5e8944b4d84f9662bd26db257f8934a443c70161 |
| DigiCert_Global_Root_G2 | cb3ccbb76031e5e0138f8dd39a23f9de47ffc35e43c1144cea27d46a5ab1cb5f |
| GlobalSign_Root_CA | ebd41040e4bb3ec742c9e381d31ef2a41a48b6685c96e7cef3c1df6cd4331c99 |
| GlobalSign_Root_CA_-_R3 | cbb522d7b7f127ad6a0113865bdf1cd4102e7d0759af635a7cf4720dc963c53b |
| USERTrust_RSA_Certification_Authority | e793c9b02fd8aa13e21c31228accb08119643b749c898964b1746d46c3d4cbd2 |
| ISRG_Root_X1 | 96bcec06264976f37460779acf28c5a7cfe8a3c0aae11a8ffcee05c0bddf08c6 |
| ISRG_Root_X2 | 69729b8e15a86efc177a57afb7171dfc64add28c2fca8cf1507e34453ccb1470 |
| Hongkong_Post_Root_CA_3 | 5a2fc03f0c83b090bbfa40604b0988446c7636183df9846e17101a447fb8efd6 |
