"""Check the actual panel in Chromium against a WebView2 stub."""
from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    page=b.new_page(viewport={'width':1040,'height':760})
    errors=[]
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.route('https://srm.test/**',lambda route:route.fulfill(content_type='text/html',body='<div id="root"><div class="tabs"></div></div>'))
    page.goto('https://srm.test/')
    page.evaluate("""()=>{
      window.events27=[];let w=window.chrome.webview=new EventTarget();
      w.postMessage=q=>{
        if(q.method==='picker.command'){events27.push(q.params);return}
        setTimeout(()=>w.dispatchEvent(new MessageEvent('message',{data:{id:q.id,ok:true,type:'response',result:{items:[{id:-5,name:'tire',selected:true,type:'MeshRenderer'}]}}})),1)
      }
    }""")
    page.add_script_tag(path=str(Path(__file__).resolve().parents[1]/'ui/picker.js'))
    page.locator('#open').evaluate('e=>e.click()')
    def hit(sel):page.locator(sel).evaluate('e=>e.click()')
    hit('#apply27');hit('#axes27 button:first-child');hit('#setKeys27')
    hit('#upload27');page.wait_for_function('events27.some(e=>e.action==="boardFinish")',timeout=10000)
    assert page.evaluate("""()=>{
      let data=events27.filter(e=>e.action.startsWith("rgba:")),off=0
      for(let e of data){if(e.target!==off)return false;off+=(e.action.length-5)/2}
      return off===960*540*4&&['paint:16777215,100,8969727,0','actor:0,0,-50','keys:JHKLZY0D'].every(a=>events27.some(e=>e.action===a))
    }"""),page.evaluate("events27.slice(0,4).map(e=>e.action.slice(0,50))")
    page.locator('#search27').fill('missing')
    page.wait_for_function("()=>!document.querySelector('body>div:last-of-type').shadowRoot.querySelector('#selected article')",timeout=2000)
    page.locator('#search27').fill('tire')
    page.locator('#selected article').wait_for(state='attached',timeout=2000)
    assert not errors,errors
    print('PASS UI: paint, root movement, shortcut bindings, 2073600 RGBA bytes, search')
    b.close()
