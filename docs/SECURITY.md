# Security and privacy

- Public source and clean-built binaries contain no household settings or device credentials. First-run values are blank; two independent 128-bit codes are generated locally after enabling Wi-Fi entropy.
- Wi-Fi credentials, bus data settings and device codes persist in NVS. Flash encryption is not configured: physical access may expose data. Full flash erase resets all settings. Never publish a device dump.
- SHOW CODES over physical USB is an intentional local recovery mechanism. Keep the output private. Routine logs omit Wi-Fi name/password, but may show local IPs and diagnostics.
- All local configuration, control, diagnostics and OTA routes require the web administrator code. The server requests HTTP Digest authentication and rejects an unrelated Host or Origin. **Local HTTP is not HTTPS.** Page content and uploads are not encrypted by Digest. Use only on a trusted protected LAN or setup AP. Do not expose to the internet, untrusted networks or public tunnels. OTA is authenticated but not cryptographically signed.
- Outbound API requests use public CA validation without an insecure fallback. Validate actual provider chains on a real ESP32 before release. The device requests public HKO reference weather, no GPS or account. Citybus receives only the selected stop and route for ETA queries; providers also see ordinary network metadata.
- Publish clean source and clean-generated binaries only. Exclude logs, screenshots, private config, Git history and dumps. Review commit author/email before publishing.
