#!/usr/bin/env bash
# Generate a binary FROM SOURCE; never access a configured ESP32.
set -euo pipefail
export LC_ALL=C
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
cli="${ARDUINO_CLI:-arduino-cli}"
fqbn='esp32:esp32:esp32s3:UploadSpeed=115200,FlashSize=16M,PSRAM=opi'
version='1.0.0-rc.1'
out="$root/build-output"
dist="$root/dist"
mkdir -p "$out" "$dist"
rm -f "$dist"/kortlinje-*.bin "$dist/SHA256SUMS.txt" "$dist/BUILD_INFO.txt"
"$cli" core list | grep -E '^esp32:esp32[[:space:]]+3\.3\.12([[:space:]]|$)' >/dev/null || {
  echo 'Required ESP32 Arduino core 3.3.12 missing.' >&2; exit 1;
}
sh tests/run_host_tests.sh | tee "$out/HOST_TEST_RESULTS.txt"
"$cli" compile --fqbn "$fqbn" --output-dir "$out" firmware/kortlinje_smart_clock 2>&1 | tee "$out/compile.log"
python3 - "$out" "$dist" "$version" <<'PY'
from pathlib import Path
import hashlib,re,shutil,sys
out,dist=map(Path,sys.argv[1:3]);version=sys.argv[3]
log=(out/'compile.log').read_text()
m=re.search(r'Sketch uses ([0-9,]+) bytes.*?Maximum is ([0-9,]+) bytes',log)
if not m: raise SystemExit('Could not verify app partition usage; no binary exported.')
used,capacity=map(lambda t:int(t.replace(',','')),m.groups())
headroom=(capacity-used)/capacity
if capacity!=1_310_720 or headroom<0.08:
    raise SystemExit(f'RELEASE BLOCKED: {used}/{capacity}, headroom {headroom:.2%}. Expected 1,310,720-byte app partition and >=8% free.')
app=out/'kortlinje_smart_clock.ino.bin'
merged=out/'kortlinje_smart_clock.ino.merged.bin'
if not app.is_file() or not merged.is_file():
    raise SystemExit('Expected app and merged flash images missing. Do not guess offsets.')
if app.stat().st_size==0 or merged.stat().st_size<=app.stat().st_size:
    raise SystemExit('Unexpected binary sizes; inspect build output.')
firmware=[(app,dist/f'kortlinje-{version}-ota.bin'),(merged,dist/f'kortlinje-{version}-first-flash.bin')]
for src,dst in firmware: shutil.copyfile(src,dst)
(dist/'SHA256SUMS.txt').write_text(''.join(f'{hashlib.sha256(p.read_bytes()).hexdigest()}  {p.name}\n' for _,p in firmware))
(dist/'BUILD_INFO.txt').write_text(f'Public candidate {version}\nESP32-S3, 16 MB flash, 8 MB OPI PSRAM\nESP32 Arduino core 3.3.12\nApplication {used} / {capacity} bytes; headroom {headroom:.2%}\nCandidate only until hardware and live API checks pass.\n')
print(f'Application: {used}/{capacity} bytes, {headroom:.2%} headroom. Binary artifacts exported.')
PY
