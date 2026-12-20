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
    let tree=[],layout=false,handleMode=0,filter=0,gpuPick=false,saveToken=0,mode=false, hidden=false, gameLine=true;
    window.historyLog=[];window.chosenId=0;
    w.postMessage=q=>{
      historyLog.push(q.method);
      if(q.method==='picker.image'){
        if(q.params.offset!==(window.imgCount||0))window.badImage=true;
        window.imgCount=q.params.offset+q.params.data.length/6;
      }
      if(q.method==='picker.command'){
        if(/^(delta:|multi:|multiEnd)/.test(q.params.action))(window.batchLog??=[]).push(q.params.action);
        if(q.params.action==='monitor')window.mon=!!q.params.target;
        if(q.params.action==='filter')filter=q.params.target;
        if(q.params.action==='gpuPick')gpuPick=!!q.params.target;
        if(q.params.action==='tree')tree=[[3,0,'root'],[-5,3,'chair']];
        if(q.params.action==='handles')handleMode=q.params.target;
        if(q.params.action==='savePaths'||q.params.action==='saveLayout'){
          layout=q.params.action==='saveLayout';saveToken=q.params.target;
        }
        if(q.params.action==='propBegin'||q.params.action==='propEnd'){
          (window.gestures??=[]).push(q.params.action);return
        }
        if(q.params.action==='gameLine')gameLine=true;
        if(q.params.action==='windowLine')gameLine=false;
        if(q.params.action==='worldLine')gameLine=true;
        window.lineMode=gameLine;window.lastAction=q.params.action;window.lastTarget=q.params.target;
        if(q.params.action==='viewport')window.viewportChanged=true;
        if(q.params.action==='segment')window.exported=true;
        if(q.params.action==='candidate')window.chosenId=q.params.target;
        if(q.params.action==='on')mode=true;
        if(q.params.action==='hide')hidden=true;
        if(q.params.action==='one'&&q.params.target===-5)hidden=false;
      }
      const result=q.method==='picker.state'?{keyWarnings:1,monitor:!!window.mon,tree,mode,gameLine,filter,gpuPick,saveToken,handleMode,paths:layout?'L1;-1;6162:H,':'6162,',lineInfo:gameLine?'3D':'Win32',transform:{id:-5,values:[[0,0,0],[0,0,0],[1,1,1]]},items:[{id:-5,name:'<img src=x>',label:'道具',parent:'舞台',type:'MeshRenderer',selected:true,hidden,visible:!hidden},{id:-42,name:'stage',candidate:true,rank:1,visible:true}]}:{items:[]};
      if(q.method==='picker.state'&&window.lastAction==='actorArm')Object.assign(result,{actorSource:-5,actorChoices:[[42,'Rig',3]]});
      if(q.method==='picker.state'&&window.lastAction==='actorAt:42')result.actor=-5;
      if(q.method==='picker.state'&&window.multiMode)result.items[1]={id:12,name:'chair2',type:'MeshRenderer',selected:true,visible:true};
      setTimeout(()=>w.dispatchEvent(new MessageEvent('message',{data:{v:1,type:'response',id:q.id,ok:true,result}})),5);
    }""")
    page.goto('https://gakusmm.local/index.html')
    page.wait_for_selector('#root button',timeout=4000)
    print(page.locator('#root').inner_text()[:120])
    page.wait_for_function("document.querySelector('footer span')?.textContent==='GakuSRM · Web UI'",timeout=3000)
    page.evaluate("document.querySelector('footer span').textContent='GakuSMM · Web UI'")
    page.wait_for_function("document.querySelector('footer span').textContent==='GakuSRM · Web UI'",timeout=3000)
    page.locator('#srm-density').click()
    assert page.locator('#srm-density').get_attribute('aria-pressed')=='true'
    page.locator('#srm-float').click()
    page.locator('#srm-float').filter(has_text='关闭小窗').wait_for(timeout=3000)
    assert page.evaluate('[lastAction,lastTarget]')==['monitor',1]
    page.locator('#srm-float').click()
    page.locator('#srm-float').filter(has_text='置顶小窗').wait_for(timeout=3000)
    assert page.evaluate('[lastAction,lastTarget]')==['monitor',0]
    for width in (390,600,780,900):
        page.set_viewport_size({'width':width,'height':620})
        for i in (1,2,3,0):
            page.locator('.tabs .tab').nth(i).click(timeout=2000)
            assert page.locator('.app').evaluate('e=>e.scrollWidth<=e.clientWidth+1'),(i,width)
            if i==3:assert page.locator('aside.full').evaluate('e=>e.scrollWidth<=e.clientWidth+1'),width
    print('PASS four tab widths, monitor open/close RPC and compact mode')
    page.locator('#open').click()
    page.locator('#enabled').check()
    page.locator('#selected article').wait_for(timeout=2000)
    assert '#-5' in page.locator('#selected article').inner_text()
    assert page.locator('#selected img').count()==0
    page.evaluate("""window.chrome.webview.dispatchEvent(new MessageEvent('message',{
      data:{id:123,type:'response',ok:false,error:{code:'picker_queue_full'}}}))""")
    page.locator('#queueWarning').click(timeout=2000)
    assert page.locator('#queueWarning').is_hidden()
    page.locator('#entitySearch').fill('missing')
    assert page.locator('#selected article').count()==0
    for query in ('#-5','舞台','道具','IMG'):
        page.locator('#entitySearch').fill(query)
        assert page.locator('#selected article').count()==1
    page.locator('#entitySearch').fill('')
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
    page.locator('#jump').get_by_text('材质',exact=True).click()
    page.locator('#paint').click()
    assert page.evaluate('[lastAction,lastTarget]')==['tint:S,3721197,100,16766368,0,',-5]
    page.locator('#jump').get_by_text('角色',exact=True).click()
    page.locator('#actorArm').click()
    assert page.evaluate('[lastAction,lastTarget]')==['actorArm',-5]
    page.locator('#bindParent').click(timeout=3000)
    assert page.evaluate('[lastAction,lastTarget]')==['actorAt:42',-5]
    page.locator('#actorState').filter(has_text='已绑定').wait_for(timeout=2500)
    assert page.locator('#poseControls').is_enabled()
    page.locator('#jump').get_by_text('键位',exact=True).click()
    assert 'Ctrl+8' in page.locator('#keyWarning').inner_text()
    page.locator('#keyGrid input').last.press('F1')
    assert '保留' in page.locator('#keyNote').inner_text()
    page.locator('#keyGrid input').last.press('Control+j')
    page.locator('#keySave').click()
    assert '重复' in page.locator('#keyNote').inner_text()
    page.locator('#keyGrid input').last.press('Control+Shift+F6')
    page.locator('#keySave').click()
    assert page.evaluate('lastAction')=='keys:14a14813814b14c13915a159130375'
    page.locator('#jump').get_by_text('背景',exact=True).click()
    page.locator('#pictureType').select_option('gradient')
    page.locator('#useImage').click()
    page.locator('#photoNote').filter(has_text='已发送').wait_for(timeout=8000)
    assert page.evaluate('lastAction')=='picture'
    assert page.evaluate("imgCount===1280*720&&!window.badImage")
    page.locator('#pictureType').select_option('photo')
    page.locator('#photoFile').set_input_files({'name':'test.png','mimeType':'image/png','buffer':page.locator('#preview').screenshot()})
    page.locator('#photoNote').filter(has_text='test.png').wait_for(timeout=4000)
    print('PASS custom key collision, tint, actor, local PNG, gradient and 113 acknowledged chunks')
    page.locator('#studio summary').click()
    page.locator('#backdrop').click()
    assert page.evaluate('[lastAction,lastTarget]')==['backdrop',65280]
    page.locator('#photoModel').click()
    assert page.evaluate('[lastAction,lastTarget]')==['photoModel',-5]
    page.locator('#propTools summary').click()
    for i in range(3):
        page.locator('#operation').select_option(str(i))
        z=page.locator('#axes input').last
        z.click()
        z.fill('2.125')
        page.wait_for_timeout(350)
        z.press('Enter')
        assert page.evaluate('[lastAction,lastTarget]')==['prop'+str(i)+'2=2.125000',-5]
        z.click();z.fill('7');z.press('Escape')
        assert page.evaluate('lastAction')=='prop'+str(i)+'2=2.125000'
    x=page.locator('#axes input').first
    box=x.bounding_box()
    page.mouse.move(box['x']+5,box['y']+6);page.mouse.down()
    page.mouse.move(box['x']+35,box['y']+6,steps=5);page.mouse.up()
    assert page.evaluate('[lastAction,lastTarget]')==['prop20=1.300000',-5]
    assert page.evaluate('gestures')==['propBegin','propEnd']
    page.evaluate('window.multiMode=true')
    page.locator('#valueMode').filter(has_text='多选').wait_for(timeout=2500)
    x.click();x.fill('0.125');x.press('Enter')
    assert page.evaluate('batchLog')==['multi:20:-5,12,','delta:0.125000','multiEnd'], page.evaluate('batchLog')
    box=x.bounding_box()
    page.mouse.move(box['x']+5,box['y']+6);page.mouse.down()
    page.mouse.move(box['x']+35,box['y']+6,steps=5);page.mouse.up()
    assert page.evaluate('batchLog.slice(-2)')==['delta:0.300000','multiEnd'],page.evaluate('batchLog')
    page.evaluate('window.multiMode=false')
    page.locator('#valueMode').filter(has_text='单选').wait_for(timeout=2500)
    page.locator('#handles').check()
    assert page.evaluate('[lastAction,lastTarget]')==['handles',3]
    page.locator('#operation').select_option('0')
    assert page.evaluate('[lastAction,lastTarget]')==['handles',1]
    page.locator('#handles').uncheck()
    page.locator('#duplicate').click()
    assert page.evaluate('[lastAction,lastTarget]')==['duplicate',-5]
    page.locator('#space').select_option('1')
    assert page.evaluate('[lastAction,lastTarget]')==['world',1]
    page.locator('#snap').select_option('0.25')
    assert page.evaluate('[lastAction,lastTarget]')==['step0',250]
    page.locator('#nudge button').last.click()
    assert page.evaluate('lastAction')=='nudge02+'
    page.locator('#hierarchy > summary').click()
    page.locator('#branchList details summary button').click(timeout=3000)
    assert page.evaluate('[lastAction,lastTarget]')==['branch',3]
    print('PASS duplicate, coordinate mode, snap, group offset and hierarchy')
    page.locator('#layouts summary').click()
    page.locator('#layoutSlot').select_option('2')
    page.locator('#saveLayout').click()
    page.get_by_text('布局 2 已保存',exact=True).wait_for(timeout=3500)
    page.wait_for_timeout(200)
    page.locator('#loadLayout').click()
    assert page.evaluate('lastAction')=='layout:L1;-1;6162:H,'
    print('PASS gesture boundaries, handle mode, layout slot persistence')
    page.locator('#resetOne').click()
    assert page.evaluate('[lastAction,lastTarget]')==['resetProps',-5]
    print('PASS photography and transform commands')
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
    assert page.locator('#srm-density').get_attribute('aria-pressed')=='true'
    assert page.locator('#width').input_value()=='48'
    assert page.locator('#keyGrid input').last.input_value()=='Ctrl+Shift+F6'
    print('PASS preset save/load and persisted width after reload')
    assert 'scene.list'  in page.evaluate('historyLog')
    assert not errors,errors
    print('PASS original UI, picker state, toggle, negative ID, escape, hide, restore, close')
    browser.close()
