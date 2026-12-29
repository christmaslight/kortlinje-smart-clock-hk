#!/usr/bin/env python3
"""Build static USB installer from already verified public release images."""
from pathlib import Path
import hashlib, json, shutil, tempfile
root = Path(__file__).resolve().parents[1]
dist = root / 'dist'
web = root / 'web'
target = root / 'web-dist'
manifest = json.loads((web/'manifest.json').read_text())
version = manifest['version']
name = f'kortlinje-{version}-first-flash.bin'
assert manifest['new_install_prompt_erase'] is False
assert manifest['new_install_improv_wait_time'] == 0
assert manifest['builds'] == [{'chipFamily':'ESP32-S3','parts':[{'path':f'firmware/{name}','offset':0}]}]
checksums = {}
for line in (dist/'SHA256SUMS.txt').read_text().splitlines():
    digest, filename = line.split()
    checksums[filename] = digest
first = dist/name
assert first.stat().st_size == 16*1024*1024
actual = hashlib.sha256(first.read_bytes()).hexdigest()
assert actual == checksums[name]
with tempfile.TemporaryDirectory(dir=root) as tmp:
    stage = Path(tmp)/'web-dist'
    shutil.copytree(web, stage, ignore=shutil.ignore_patterns('*.bin','SHA256SUMS.txt'))
    firmware = stage/'firmware'
    firmware.mkdir(exist_ok=True)
    shutil.copyfile(first, firmware/name)
    (firmware/'SHA256SUMS.txt').write_text(f'{actual}  {name}\n')
    shutil.copyfile(root/'LICENSE', stage/'LICENSE')
    shutil.copyfile(root/'THIRD_PARTY_NOTICES.md',stage/'THIRD_PARTY_NOTICES.md')
    shutil.copytree(root/'docs/firmware-licences',stage/'docs/firmware-licences')
    shutil.copyfile(root/'docs/BINARY_PROVENANCE.md',stage/'docs/BINARY_PROVENANCE.md')
    for doc in ('RELINK.md','PUBLICATION_AUDIT.md','VERIFICATION.md','CA_ROOTS.md'):
        shutil.copyfile(root/'docs'/doc,stage/'docs'/doc)
    (stage/'.nojekyll').touch()
    if target.exists():
        shutil.rmtree(target)
    stage.rename(target)
print(f'Static installer verified: {name}, SHA-256 {actual}')
