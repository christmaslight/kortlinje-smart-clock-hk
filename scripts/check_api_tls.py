#!/usr/bin/env python3
"""Validate the selected public trust anchors against live API TLS endpoints.
Run on a direct network (not a TLS-intercepting proxy). No bus stops, locations,
credentials, or API payloads are sent. This is supplementary to ESP32 testing.
"""
import socket
import ssl
from pathlib import Path

roots = Path(__file__).resolve().parents[1] / "docs" / "public_api_roots.pem"
context = ssl.create_default_context(cafile=str(roots))
for host in ("rt.data.gov.hk", "data.weather.gov.hk", "api.open-meteo.com"):
    with socket.create_connection((host, 443), timeout=10) as sock:
        with context.wrap_socket(sock, server_hostname=host) as tls:
            print(host, tls.version(), "validated with the selected public CA roots")
