const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const {webcrypto} = require('node:crypto');
const root=path.resolve(__dirname,'../web-dist');
function nodes(ids){
  return Object.fromEntries(ids.map(id=>[id,{checked:false,disabled:false,dataset:{},textContent:'',listeners:{},addEventListener(k,f){this.listeners[k]=f;}}]));
}
const timers={setTimeout,clearTimeout,setInterval,clearInterval};
async function installTest(supported=true,badHash=false){
  const el=nodes(['hardware','erase','install','status']);
  const context=vm.createContext({document:{querySelector:id=>el[id.slice(1)]},window:{isSecureContext:true},navigator:supported?{serial:{}}:{},customElements:{whenDefined:()=>Promise.resolve()},URL,Uint8Array,crypto:webcrypto,...timers,
    fetch:async u=>{
      const name=typeof u==='string'?u:new URL(u).pathname;
      const local=path.join(root,name.replace(/^\.\//,'').replace(/^\//,''));
      if(badHash && local.endsWith('SHA256SUMS.txt'))return {ok:true,text:async()=> '0'.repeat(64)+'  bad.bin'};
      const data=fs.readFileSync(local);return {ok:true,url:'http://localhost/'+name.replace(/^\.\//,''),json:async()=>JSON.parse(data),text:async()=>data.toString(),arrayBuffer:async()=>data.buffer.slice(data.byteOffset,data.byteOffset+data.byteLength)};
    }});
  vm.runInContext(fs.readFileSync(path.join(root,'install.js'),'utf8'),context);
  await new Promise(r=>setTimeout(r,500));
  assert.equal(el.install.disabled,true);
  if(!supported || badHash){assert.equal(el.status.dataset.error,'true');return;}
  assert.match(el.status.textContent,/Installer ready/);
  el.hardware.checked=true;el.hardware.listeners.change();assert.equal(el.install.disabled,true);
  el.erase.checked=true;el.erase.listeners.change();assert.equal(el.install.disabled,false);
  el.erase.checked=false;el.erase.listeners.change();assert.equal(el.install.disabled,true);
}
async function setupTest(){
  const el=nodes(['read','clear','status','codes']);
  let controller,closed=false;
  const readable=new ReadableStream({start(c){controller=c}});
  const writable=new WritableStream({write(b){
    assert.equal(new TextDecoder().decode(b),'SHOW CODES\n');
    const encode=s=>new TextEncoder().encode(s);
    controller.enqueue(encode('Setup Wi-Fi: IKEA-Clock-Setup\r\nSetup Wi-Fi password: '+'a'.repeat(32)+'\r\nWeb username: admin\r\n'));
    controller.enqueue(encode('Web password: '+'b'.repeat(32)+'\r\n'));
  }});
  const context=vm.createContext({document:{querySelector:id=>el[id.slice(1)]},window:{isSecureContext:true},navigator:{serial:{requestPort:async()=>({readable,writable,open:async o=>assert.equal(o.baudRate,115200),close:async()=>{closed=true}})}},TextEncoder,TextDecoder,...timers});
  vm.runInContext(fs.readFileSync(path.join(root,'setup.js'),'utf8'),context);
  await el.read.listeners.click();
  assert.match(el.codes.textContent,/a{32}/);
  assert.match(el.codes.textContent,/b{32}/);
  assert.equal(closed,true);
  assert.equal(el.read.disabled,false);
  el.clear.listeners.click();
  assert.match(el.codes.textContent,/No codes/);
}
(async()=>{await installTest();await installTest(false);await installTest(true,true);await setupTest();console.log('PASS: acknowledgement gating, exact image checksum, unsupported browser, corrupt checksum rejection, mocked USB code recovery and clear.');})().catch(e=>{console.error(e);process.exitCode=1});
