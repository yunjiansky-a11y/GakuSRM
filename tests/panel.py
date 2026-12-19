"""Run with Python Playwright, passing the path to the installed GakuSRM.UI."""
import sys
from pathlib import Path
from playwright.sync_api import sync_playwright
ui=Path(sys.argv[1])
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path=sys.argv[2],args=['--no-sandbox'])
    page=browser.new_page(viewport={'width':900,'height':620})
    errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.route('https://gakusmm.local/**',lambda route:route.fulfill(path=ui/route.request.url.split('local/')[1].split('?')[0]))
    page.add_init_script("""window.chrome=window.chrome||{};
    const w=window.chrome.webview=new EventTarget();
    let filter=0,gpuPick=false,saveToken=0,mode=false, hidden=false, gameLine=true;
    window.historyLog=[];window.chosenId=0;
    w.postMessage=q=>{
      historyLog.push(q.method);
      if(q.method==='picker.command'){
        if(q.params.action==='filter')filter=q.params.target;
        if(q.params.action==='gpuPick')gpuPick=!!q.params.target;
        if(q.params.action==='savePaths')saveToken=q.params.target;
        if(q.params.action==='gameLine')gameLine=true;
        if(q.params.action==='windowLine')gameLine=false;
        if(q.params.action==='worldLine')gameLine=true;
        window.lineMode=gameLine;window.lastAction=q.params.action;
        if(q.params.action==='viewport')window.viewportChanged=true;
        if(q.params.action==='segment')window.exported=true;
        if(q.params.action==='candidate')window.chosenId=q.params.target;
        if(q.params.action==='on')mode=true;
        if(q.params.action==='hide')hidden=true;
        if(q.params.action==='one'&&q.params.target===-5)hidden=false;
      }
      const result=q.method==='picker.state'?{mode,gameLine,filter,gpuPick,saveToken,paths:'6162,',lineInfo:gameLine?'3D':'Win32',items:[{id:-5,name:'<img src=x>',label:'道具',parent:'舞台',type:'MeshRenderer',selected:true,hidden,visible:!hidden},{id:-42,name:'stage',candidate:true,rank:1,visible:true}]}:{items:[]};
      setTimeout(()=>w.dispatchEvent(new MessageEvent('message',{data:{v:1,type:'response',id:q.id,ok:true,result}})),5);
    }""")
    page.goto('https://gakusmm.local/index.html')
    page.wait_for_selector('#root button',timeout=4000)
    print(page.locator('#root').inner_text()[:120])
    page.wait_for_function("document.querySelector('footer span')?.textContent==='GakuSRM · Web UI'",timeout=3000)
    page.evaluate("document.querySelector('footer span').textContent='GakuSMM · Web UI'")
    page.wait_for_function("document.querySelector('footer span').textContent==='GakuSRM · Web UI'",timeout=3000)
    page.locator('#open').click()
    page.locator('#enabled').check()
    page.locator('#selected article').wait_for(timeout=2000)
    assert '#-5' in page.locator('#selected article').inner_text()
    assert page.locator('#selected img').count()==0
    page.locator('aside section').get_by_text('隐藏',exact=True).click()
    page.locator('#hidden button').click(timeout=2000)
    page.locator('#hidden button').wait_for(state='detached',timeout=2000)
    assert page.locator('#enabled').is_checked()
    page.locator('#candidates button').click(timeout=2000)
    assert page.evaluate('window.chosenId')==-42
    assert page.locator('#paths button').all_text_contents()==['实体描边','外部浮层']
    assert page.locator('aside [id^=canvas]').count()==0
    for active,other,label in [('windowLine','worldLine','Win32'),('worldLine','windowLine','3D')]*2:
        page.locator('#'+active).click()
        page.get_by_text(label,exact=True).wait_for(timeout=2500)
        assert page.locator('#'+active).get_attribute('aria-pressed')=='true'
        assert page.locator('#'+other).get_attribute('aria-pressed')=='false'
    print('PASS two mutually exclusive outline options, repeated switching')
    page.locator('#viewport').click()
    assert page.evaluate('window.viewportChanged')
    page.get_by_text('导出实例分割',exact=True).click()
    assert page.evaluate('window.exported')
    page.locator('#close').click()
    assert page.locator('#open').is_visible()
    page.locator('#srm-picker-tab').click()
    assert page.locator('aside.full').is_visible()
    page.locator('#gpuPick').check()
    page.locator('#filter').select_option('1')
    page.locator('#selectFiltered').click(timeout=2500)
    assert page.locator('#gpuPick').is_checked()
    for action in ('selectFiltered','group','sameMesh'):
        page.locator('#'+action).click()
        assert page.evaluate('window.lastAction')==action
    print('PASS GPU toggle, filters and group commands')
    page.locator('#expand').click()
    assert page.evaluate('window.lastAction')=='expand'
    page.locator('#mute').click()
    assert page.evaluate('window.lastAction')=='mute'
    page.get_by_text('描边设置',exact=True).click()
    page.locator('#width').evaluate("e=>{e.value=48;e.dispatchEvent(new Event('change'))}")
    assert page.evaluate("localStorage.getItem('GakuSRM.width')")=='48'
    page.get_by_text('场景显隐预设',exact=True).click()
    page.locator('#savePaths').click()
    page.get_by_text('预设 1 已保存 1 项',exact=True).wait_for(timeout=3000)
    page.locator('#loadPaths').click()
    assert page.evaluate("window.lastAction")== "loadPaths:6162,"
    page.locator('.tabs .tab').first.click()
    assert page.locator('aside').is_hidden()
    print('PASS fourth tab, expand, screenshot toggle, persistent line width')
    page.reload()
    page.wait_for_selector('#srm-picker-tab',timeout=3500)
    assert page.locator('#width').input_value()=='48'
    print('PASS preset save/load and persisted width after reload')
    assert 'scene.list'  in page.evaluate('historyLog')
    assert not errors,errors
    print('PASS original UI, picker state, toggle, negative ID, escape, hide, restore, close')
    browser.close()
