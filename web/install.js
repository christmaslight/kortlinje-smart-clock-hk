'use strict';
const hardware = document.querySelector('#hardware');
const erase = document.querySelector('#erase');
const install = document.querySelector('#install');
const status = document.querySelector('#status');
let ready = false;
install.disabled = true;
function update(){
  install.disabled = !(ready && hardware.checked && erase.checked);
}
hardware.addEventListener('change', update);
erase.addEventListener('change', update);
async function check(){
  if (!window.isSecureContext || !('serial' in navigator)){
    status.textContent = 'Use desktop Chrome or Edge, via HTTPS or localhost. / 請用電腦版 Chrome 或 Edge，以 HTTPS 或 localhost 開啟。';
    status.dataset.error = 'true';
    return;
  }
  try {
    await Promise.race([customElements.whenDefined('esp-web-install-button'),new Promise((_,reject)=>setTimeout(()=>reject(Error('Installer not loaded')),6000))]);
    const m=await fetch('./manifest.json',{cache:'no-store'});
    if(!m.ok) throw Error('Missing manifest');
    const manifest=await m.json();
    const part=manifest.builds[0].parts[0];
    if (manifest.builds.length !== 1 || manifest.builds[0].chipFamily !== 'ESP32-S3' || part.offset !== 0 || manifest.new_install_prompt_erase !== false) throw Error('Invalid manifest');
    const binary=await fetch(new URL(part.path,m.url));
    const sums=await fetch('./firmware/SHA256SUMS.txt');
    if(!binary.ok || !sums.ok) throw Error('Missing firmware or checksum');
    const bytes=await binary.arrayBuffer();
    if(bytes.byteLength !== 16777216) throw Error('Invalid binary length');
    const expected=(await sums.text()).trim().split(/\s+/);
    const actual=Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',bytes)),x=>x.toString(16).padStart(2,'0')).join('');
    if(expected[0]!==actual || expected[1]!==part.path.split('/').pop()) throw Error('Invalid checksum');
    ready=true;
    status.textContent='Installer ready. Confirm both checks above. / 安裝器已就緒，請確認上面兩項。';
    update();
  } catch(e) {
    status.textContent='Installer files could not be verified. Use the complete installer package and serve it over HTTP(S). / 無法核對安裝檔案，請使用完整安裝套件及 HTTP(S) 網頁伺服器。';
    status.dataset.error='true';
  }
}
check();
