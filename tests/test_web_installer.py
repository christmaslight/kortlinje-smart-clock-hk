"""Browser-only smoke tests. No device access or real credentials.
Run with python and playwright installed, plus Chromium:
python3 tests/test_web_installer.py http://127.0.0.1:8765
"""
from playwright.sync_api import sync_playwright, expect
import sys, os
base=sys.argv[1] if len(sys.argv)>1 else 'http://127.0.0.1:8765'
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path=os.environ.get('CHROMIUM_PATH','/usr/bin/chromium'),args=['--no-sandbox'])
    page=browser.new_page(viewport={'width':900,'height':900})
    errors=[]
    external=[]
    page.on('pageerror',lambda e: errors.append(str(e)))
    page.on('request',lambda r: external.append(r.url) if not r.url.startswith(base) else None)
    page.goto(base)
    expect(page.locator('#status')).to_contain_text('Installer ready', timeout=15000)
    expect(page.locator('#install')).to_be_disabled()
    page.locator('#hardware').check()
    expect(page.locator('#install')).to_be_disabled()
    page.locator('#erase').check()
    expect(page.locator('#install')).to_be_enabled()
    page.locator('#hardware').uncheck()
    expect(page.locator('#install')).to_be_disabled()
    # Never activate the actual flashing tool during automated checks.
    assert page.locator('esp-web-install-button').get_attribute('manifest') == './manifest.json'
    page.goto(base+'/setup.html')
    expect(page.locator('#read')).to_be_enabled()
    expect(page.locator('#codes')).to_contain_text('No codes')
    # Mock the serial interface, using synthetic credentials not from a device.
    page.evaluate("""() => {
      let controller;
      let writes=0;
      const readable=new ReadableStream({start(c){controller=c}});
      const writable=new WritableStream({write(bytes){
        if (new TextDecoder().decode(bytes) !== 'SHOW CODES\\n') throw new Error('unexpected command');
        if(++writes === 1){
          const encoder=new TextEncoder();
          controller.enqueue(encoder.encode('Setup Wi-Fi: IKEA-Clock-Setup\\r\\nSetup Wi-Fi password: '+ 'a'.repeat(32)+'\\r\\nWeb username: admin\\r\\n'));
          controller.enqueue(encoder.encode('Web password: '+'b'.repeat(32)+'\\r\\n'));
        }
      }});
      Object.defineProperty(navigator,'serial',{configurable:true,value:{requestPort:async()=>({open:async(opts)=>{if(opts.baudRate!==115200)throw Error('wrong baud')},readable,writable,close:async()=>{}})}});
    }""")
    page.locator('#read').click()
    expect(page.locator('#codes')).to_contain_text('a'*32)
    expect(page.locator('#codes')).to_contain_text('b'*32)
    expect(page.locator('#read')).to_be_enabled()
    page.locator('#clear').click()
    expect(page.locator('#codes')).to_contain_text('No codes')
    assert not external, external
    assert not errors, errors
    # Test blocked browser branch.
    blocked=browser.new_page()
    blocked.add_init_script("delete Navigator.prototype.serial;")
    blocked.goto(base)
    expect(blocked.locator('#status')).to_contain_text('Use desktop Chrome or Edge')
    expect(blocked.locator('#install')).to_be_disabled()
    blocked.goto(base+'/setup.html')
    expect(blocked.locator('#read')).to_be_disabled()
    browser.close()
print('PASS: local installer loads, binary available, acknowledgement gate, blocked browser, mock USB setup response and clear, no external requests.')
