'use strict';
const readButton=document.querySelector('#read'), clearButton=document.querySelector('#clear'), status=document.querySelector('#status'), codes=document.querySelector('#codes');
const supported=window.isSecureContext && 'serial' in navigator;
const empty='No codes displayed / 未讀取密碼';
readButton.disabled=!supported;
status.textContent=supported?'Ready / 已就緒':'Use desktop Chrome or Edge via HTTPS or localhost. / 請用電腦版 Chrome 或 Edge，以 HTTPS 或 localhost 開啟。';
clearButton.addEventListener('click',()=>{codes.textContent=empty;});
function extract(text){
  const patterns=[/^Setup Wi-Fi: ([^\r\n]+)$/m,/^Setup Wi-Fi password: ([^\r\n]+)$/m,/^Web username: ([^\r\n]+)$/m,/^Web password: ([^\r\n]+)$/m];
  const results=patterns.map(p=>text.replace(/\r/g,'').match(p));
  if(results.some(x=>!x)) return null;
  if(!/^[a-fA-F0-9]{32}$/.test(results[1][1]) || !/^[a-fA-F0-9]{32}$/.test(results[3][1])) return null;
  return results.map(x=>x[0]).join('\n');
}
readButton.addEventListener('click',async()=>{
  readButton.disabled=true; clearButton.disabled=true; codes.textContent=empty;
  let port,reader,writer,timer,sendTimer,opened=false,finished=false,buffer='';
  try {
    port=await navigator.serial.requestPort();
    await port.open({baudRate:115200}); opened=true;
    reader=port.readable.getReader(); writer=port.writable.getWriter();
    status.textContent='Waiting for device / 正等待裝置…';
    const send=()=>writer.write(new TextEncoder().encode('SHOW CODES\n')).catch(()=>{});
    await send(); sendTimer=setInterval(send,2000);
    timer=setTimeout(()=>reader.cancel().catch(()=>{}),15000);
    const decoder=new TextDecoder();
    while(true){
      const {value,done}=await reader.read();
      if(done) break;
      buffer=(buffer+decoder.decode(value,{stream:true})).slice(-8192);
      const result=extract(buffer);
      if(result){codes.textContent=result;finished=true;break;}
    }
    if(!finished) throw Error('No complete response');
    status.textContent='Codes received; USB released. / 已讀取密碼，USB 序列埠已釋放。';
  } catch(e) {
    status.textContent='Could not read codes. Close other serial tools, check UART port, reset the board and retry. / 未能讀取密碼，請關閉其他序列埠工具、確認 UART 插口、重啟開發板再試。';
    codes.textContent=empty;
  } finally {
    clearInterval(sendTimer);clearTimeout(timer);buffer='';
    if(reader){try{await reader.cancel()}catch{}reader.releaseLock();}
    if(writer)writer.releaseLock();
    if(opened){try{await port.close()}catch{}}
    readButton.disabled=!supported;clearButton.disabled=false;
  }
});
