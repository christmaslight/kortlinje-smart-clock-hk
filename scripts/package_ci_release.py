"""Create release assets from the independently successful RC1 CI artifact."""
from pathlib import Path
import hashlib, json, shutil, sys, zipfile
root=Path(__file__).resolve().parents[1]
artifact,core,out=map(Path,sys.argv[1:])
out.mkdir(parents=True,exist_ok=True)
sha=lambda b:hashlib.sha256(b).hexdigest()
first='kortlinje-1.0.0-rc.1-first-flash.bin'
ota='kortlinje-1.0.0-rc.1-ota.bin'
expected={first:'a41fdc8665f0839290ec3614eae196000d9a5efbdff7facd8cbff9a06f5ffc6c',ota:'6fe4d9af5760e4529fad3d4f670dc96fb91565e9e6b3d7002106f4da0950cace'}
for name,digest in expected.items():
 path=artifact/'dist'/name
 assert sha(path.read_bytes())==digest,name
 shutil.copyfile(path,out/name)
assert (out/first).stat().st_size==16*1024*1024
assert (out/first).read_bytes()[0x10000:0x10000+(out/ota).stat().st_size]==(out/ota).read_bytes()
(out/'SHA256SUMS.txt').write_text(''.join(f'{expected[n]}  {n}\n' for n in [ota,first]))
assert (artifact/'dist'/'SHA256SUMS.txt').read_bytes()==(out/'SHA256SUMS.txt').read_bytes()
assert sha((artifact/'web-dist'/'firmware'/first).read_bytes())==expected[first]
assert 'Application 1203215 / 1310720 bytes; headroom 8.20%' in (artifact/'dist'/'BUILD_INFO.txt').read_text()
assert sha(core.read_bytes())=='87401004f279a206781e368b66098a8383b7cf87cce7811a6afd0163503fa78f'
rows=json.loads((root/'docs/firmware-licences/linked-source-manifest.json').read_text())
with zipfile.ZipFile(core) as vendor, zipfile.ZipFile(out/'arduino-esp32-3.3.12-linked-source.zip','w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
 for row in rows:
  name=row['name']
  if name=='README.txt': b=row['text'].encode()
  elif name.endswith('/LICENSE.md'): b=(root/'docs/firmware-licences/Arduino-ESP32-LICENSE.md').read_bytes()
  else: b=vendor.read(name.replace('arduino-esp32-3.3.12/','esp32-core-3.3.12/',1))
  assert sha(b)==row['sha256'],name
  info=zipfile.ZipInfo(name,tuple(row['date']))
  info.external_attr=row['attr']
  info.create_system=row['create_system']
  z.writestr(info,b,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
def add(z,name,b):
 info=zipfile.ZipInfo(str(name),(2026,12,29,0,0,0))
 info.external_attr=0o100644<<16
 z.writestr(info,b,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
docs=['RELINK.md','BINARY_PROVENANCE.md','VERIFICATION.md','CA_ROOTS.md','PUBLICATION_AUDIT.md']
with zipfile.ZipFile(out/'kortlinje-1.0.0-rc.1-firmware.zip','w') as z:
 for p in [out/first,out/ota,out/'SHA256SUMS.txt',artifact/'dist'/'BUILD_INFO.txt']: add(z,p.name,p.read_bytes())
 for p in [root/'LICENSE',root/'THIRD_PARTY_NOTICES.md',*(root/'docs'/name for name in docs),*(root/'docs/firmware-licences').rglob('*')]:
  if p.is_file(): add(z,p.relative_to(root),p.read_bytes())
with zipfile.ZipFile(out/'kortlinje-1.0.0-rc.1-web-installer.zip','w') as z:
 for p in sorted((artifact/'web-dist').rglob('*')):
  if not p.is_file(): continue
  rel=p.relative_to(artifact/'web-dist')
  if str(rel) in {'docs/'+x for x in docs}: continue
  if str(rel)=='.nojekyll': continue
  add(z,rel,p.read_bytes())
 for name in docs: add(z,'docs/'+name,(root/'docs'/name).read_bytes())
 add(z,'docs/firmware-licences/linked-source-manifest.json',(root/'docs/firmware-licences/linked-source-manifest.json').read_bytes())
 add(z,'.nojekyll',b'')
for p in sorted(out.iterdir()):
 if p.suffix=='.zip':
  with zipfile.ZipFile(p) as z: assert z.testzip() is None
 print(p.name,p.stat().st_size,sha(p.read_bytes()))
