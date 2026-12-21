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
      if(q.method.startsWith('release.')){
        const reply=result=>setTimeout(()=>w.dispatchEvent(new MessageEvent('message',{data:{v:1,type:'response',id:q.id,ok:true,result}})),5)
        if(q.method==='release.open'){window.openedTag=q.params.tag;return reply({accepted:true})}
        if(q.method==='release.check'){
          window.channel=q.params.preview
          const stable={tag_name:'v0.4.1',prerelease:false,body:'修复测试 <img src=x>'}
          const data=window.feed??(channel?[{tag_name:'v0.5.0-preview.9'},{tag_name:'v0.5.0-preview.12'},{tag_name:'v9.0.0',draft:true},{tag_name:'v9.0.1/../../'}]:stable)
          window.contentBytes=new TextEncoder().encode(JSON.stringify(data))
          return reply({accepted:true})
        }
        if(window.networkFailure)return reply({code:429})
        const i=q.params.offset,b=window.contentBytes.subarray(i,i+7)
        return reply({code:200,more:i+b.length<window.contentBytes.length,data:Array.from(b,x=>x.toString(16).padStart(2,'0')).join('')})
      }
      if(q.method==='picker.image'){
        if(q.params.offset!==(window.imgCount||0))window.badImage=true;
        window.imgCount=q.params.offset+q.params.data.length/6;
      }
      if(q.method==='picker.command'){
        if(/^(delta:|multi:|multiEnd)/.test(q.params.action))(window.batchLog??=[]).push(q.params.action);
        if(q.params.action==='actorAt:42')window.bound=true;
        if(q.params.action==='actorOff')window.bound=false;
        if(q.params.action==='actorRelative')window.relative=!!q.params.target;
        if(q.params.action.startsWith('ink:')){const n=Number(q.params.action.slice(4));window.ink=[n%101,+(n>=101),3]}
        if(q.params.action==='inkReset')window.ink=null;
        if(q.params.action==='actorHold')window.actorHold=!!q.params.target;
        if(q.params.action==='monitor')window.mon=!!q.params.target;
        if(q.params.action==='filter')filter=q.params.target;
        if(q.params.action==='gpuPick')gpuPick=!!q.params.target;
        if(q.params.action==='tree')tree=[[3,0,'root'],[-5,3,'chair']];
        if(q.params.action==='handles')handleMode=q.params.target;
        if(['saveActor','saveProject'].includes(q.params.action)){
          const a='1,0,-1,1,2,0,0,0,0,0,0,7,2,2,2,';
          window.savedExample=q.params.action==='saveActor'?a:'P1;6162:'+a+';|L1;-1;6162:H,;';saveToken=q.params.target
        }
        if(q.params.action==='saved')window.savedExample=null;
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
      const result=q.method==='picker.state'?{actorHold:window.actorHold!==false,actorRelative:!!window.relative,heldActors:window.relative?2:0,keyWarnings:window.warn??1,monitor:!!window.mon,tree,mode,gameLine,filter,gpuPick,saveToken,handleMode,paths:window.savedExample||(layout?'L1;-1;6162:H,;':'6162,'),lineInfo:gameLine?'3D':'Win32',transform:{id:-5,generation:'77',values:[[window.testX||0,0,0],[0,0,0],[1,1,1]]},items:[{id:-5,name:'<img src=x>',label:'道具',parent:'舞台',type:'MeshRenderer',selected:true,hidden,visible:!hidden},{id:-42,name:'stage',candidate:true,rank:1,visible:true}]}:{items:[]};
      if(q.method==='motion.state')Object.assign(result,{available:true,time:0.5});
      if(q.method==='picker.state'&&window.lastAction==='actorArm')Object.assign(result,{actorSource:-5,actorChoices:[[42,'Rig',3]]});
      if(q.method==='picker.state'&&window.bound)Object.assign(result,{actorParts:[[66,'Geo_Hair',0,0]],ink:window.ink,actor:-5,actorSource:-5,actorChoices:[[42,'hkne | CampusActorController[0]',4]]});
      if(q.method==='picker.state'&&window.empty)result.items=[];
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
    page.evaluate('window.empty=true;window.warn=0')
    page.locator('#lessonText').filter(has_text='无需开启').wait_for(timeout=3000)
    guide=page.locator('#guide summary')
    assert all(k in guide.inner_text() for k in ['Ctrl + 右键','Delete','Ctrl+8'])
    guide.click()
    assert 'Ctrl+H' in page.locator('#guideMore').inner_text()
    page.locator('#guideKeys').click()
    assert page.locator('#shortcuts').evaluate('e=>e.open')
    page.locator('#shortcuts > summary').click()
    page.evaluate('window.empty=false;window.warn=1')
    page.locator('#enabled').check()
    page.locator('#guideRestore').filter(has_text='冲突').wait_for(timeout=3000)
    assert '单按 Delete' in page.locator('#lessonText').inner_text()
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
    page.locator('#lessonText').filter(has_text='找回').wait_for(timeout=2500)
    assert '3 / 3' in page.locator('#lessonText').inner_text()
    page.locator('#hidden button').click(timeout=2000)
    page.locator('#dismiss').filter(has_text='完成').click(timeout=3000)
    assert page.locator('#lesson').is_hidden() and page.locator('#guideHint').is_visible()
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
    page.locator('#actorState').filter(has_text='已绑定 · hkne | CampusActorController[0] #42 · 4 件').wait_for(timeout=2500)
    assert page.locator('#poseControls').is_enabled()
    page.locator('#actors summary').filter(has_text='角色原生描边').click()
    page.locator('#inkWidth').fill('55')
    page.locator('#inkAuto').check()
    page.locator('#inkApply').click()
    assert page.evaluate('[lastAction,lastTarget]')==['ink:156',-5]
    page.locator('#inkState').filter(has_text='3 个材质槽 · 55% · 自动补偿').wait_for(timeout=3000)
    page.locator('#inkOff').click()
    page.locator('#inkState').filter(has_text='3 个材质槽 · 0%').wait_for(timeout=3000)
    page.locator('#inkReset').click()
    page.locator('#inkState').filter(has_text='保留原材质').wait_for(timeout=3000)
    page.locator('#actors summary').filter(has_text='角色原生描边').click()
    print('PASS actor outline UI, compensation, disable and restore')
    page.locator('#wardrobe summary').click()
    page.locator('#partsList button').click()
    assert page.evaluate('[lastAction,lastTarget]')==['partHide',66]
    page.locator('#wardrobe summary').click()
    page.locator('#presets summary').click()
    page.locator('#saveActor').click()
    page.locator('#actorNote').filter(has_text='已保存').wait_for(timeout=3000)
    page.locator('#loadActor').click()
    assert page.evaluate('lastAction').startswith('preset:1,0,-1,')
    page.locator('#presets summary').click()
    page.locator('#actorHold').uncheck()
    assert page.evaluate('[lastAction,lastTarget]')==['actorHold',0]
    page.locator('#actorHold').check()
    assert page.evaluate('[lastAction,lastTarget]')==['actorHold',1]
    page.locator('#actorMode').select_option('1')
    assert page.evaluate('[lastAction,lastTarget]')==['actorRelative',1]
    page.locator('#actorCount').filter(has_text='保持中 2 人').wait_for(timeout=2500)
    page.locator('#actorOff').click()
    page.locator('#actorMode:disabled').wait_for(timeout=2500)
    assert page.locator('#actorCount').inner_text()=='保持中 2 人'
    print('PASS actor hold mode, held count and exit editing')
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
    assert 'Ctrl+Shift+F6' in page.locator('#guideMore').text_content()
    print('PASS guide selection, recovery, conflict fallback and key remapping')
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
    page.locator('#propTools > summary').click()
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
    page.locator('#track summary').click()
    page.locator('#trackAdd').click()
    page.evaluate('window.testX=4')
    page.wait_for_timeout(1000)
    page.locator('#trackTime').fill('1')
    page.locator('#trackAdd').click()
    page.locator('#trackMotion').click()
    for _ in range(30):
        if page.evaluate('lastAction')=='frame:77:prop00=2.000000':break
        page.wait_for_timeout(100)
    else:raise AssertionError((page.evaluate('lastAction'),page.locator('#trackNote').inner_text(),page.locator('#trackFrames').inner_text(),errors))
    page.locator('#trackStop').click()
    page.locator('#trackPlay').click()
    page.get_by_text('预览结束',exact=True).wait_for(timeout=3000)
    assert page.evaluate('lastAction')=='frame:77:prop00=4.000000'
    page.locator('#track summary').click()
    page.evaluate('window.testX=0')
    print('PASS keyframe preview and mocked motion midpoint')
    page.evaluate('window.multiMode=true')
    page.locator('#valueMode').filter(has_text='多选').wait_for(timeout=2500)
    x.click();x.fill('0.125');x.press('Enter')
    assert page.evaluate('batchLog')==['multi:20:-5,12,','delta:0.125000','multiEnd'], page.evaluate('batchLog')
    box=x.bounding_box()
    page.mouse.move(box['x']+5,box['y']+6);page.mouse.down()
    page.mouse.move(box['x']+35,box['y']+6,steps=5);page.mouse.up()
    assert page.evaluate('batchLog.slice(-2)')==['delta:0.300000','multiEnd'],page.evaluate('batchLog')
    page.locator('#place summary').click()
    page.locator('#ground').click()
    assert page.evaluate('lastAction')=='place:1:0:-5,12,'
    page.locator('#rowZ').click()
    assert page.evaluate('lastAction')=='place:2:1:-5,12,'
    page.locator('#place summary').click()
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
    page.locator('#jump').get_by_text('工程',exact=True).click()
    page.locator('#saveProject').click()
    page.locator('#projectNote').filter(has_text='已保存').wait_for(timeout=3500)
    with page.expect_download(timeout=4000) as export:
        page.locator('#projectExport').click()
    project=export.value.path().read_bytes()
    page.locator('#projectSlot').select_option('2')
    def project_import(blob):
        page.locator('#projectFile').set_input_files(dict(name='test.json',mimeType='application/json',buffer=blob))
    project_import(project)
    page.locator('#projectNote').filter(has_text='已导入').wait_for(timeout=3000)
    page.once('dialog',lambda d:d.accept())
    page.locator('#loadProject').click()
    assert page.evaluate('lastAction').startswith('project:P1;6162:1,0,-1,')
    project_import(project.replace(b'7,2,2,2,',b'7,2,2,-2,'))
    page.locator('#projectNote').filter(has_text='导入失败').wait_for(timeout=3000)
    page.locator('#project summary').click()
    print('PASS tutorial, parts, actor preset, placement, project download, validation and import')
    page.locator('#layoutSlot').select_option('2')
    page.locator('#saveLayout').click()
    page.get_by_text('布局 2 已保存',exact=True).wait_for(timeout=3500)
    page.wait_for_timeout(200)
    page.locator('#loadLayout').click()
    assert page.evaluate('lastAction')=='layout:L1;-1;6162:H,;'
    with page.expect_download(timeout=4000) as download:
        page.locator('#exportLayout').click()
    blob=download.value.path().read_bytes()
    page.locator('#layoutSlot').select_option('3')
    def import_layout(data):
        page.locator('#layoutFile').set_input_files(dict(name='stage.json',mimeType='application/json',buffer=data))
    import_layout(blob)
    page.get_by_text('已导入布局 3，点击应用布局后生效',exact=True).wait_for(timeout=3000)
    for bad in [blob.replace(b'H,',b'H,V,'),blob.replace(b'6162',b'C1-6162'),blob.replace(b'H,',b'S,0,101,0,0,'),b'{}']:
        page.locator('#layoutNote').evaluate("el=>el.textContent=''")
        import_layout(bad)
        page.get_by_text('导入失败，原槽位未改动',exact=True).wait_for(timeout=3000)
    assert page.evaluate("JSON.parse(localStorage.getItem('GakuSRM.layout.v1.3')).data")=='L1;-1;6162:H,;'
    print('PASS layout JSON download, import and invalid file protection')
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
    page.locator('#srm-release').click()
    page.locator('#releaseTitle').filter(has_text='v0.4.1').wait_for(timeout=7000)
    assert page.locator('#releaseBody img').count()==0 and '修复测试' in page.locator('#releaseBody').inner_text()
    page.locator('#releaseOpen').click()
    assert page.evaluate('window.openedTag')=='v0.4.1'
    page.locator('#skipRelease').click()
    assert page.locator('#srm-release').inner_text()=='版本'
    page.reload()
    page.locator('#srm-release').click()
    assert page.locator('#releaseOffer').is_hidden()
    page.locator('#previewFeed').check()
    page.locator('#releaseCheck').click()
    page.locator('#releaseTitle').filter(has_text='v0.5.0-preview.12').wait_for(timeout=3500)
    assert page.evaluate('channel')==1
    page.locator('#laterRelease').click()
    assert page.locator('#srm-release').inner_text()=='版本'
    page.locator('#srm-release').click()
    page.evaluate('window.feed=[{tag_name:"v0.4.1-preview.9"}]')
    page.locator('#releaseCheck').click()
    page.locator('#releaseNote').filter(has_text='没有更高版本').wait_for(timeout=3000)
    page.evaluate('window.networkFailure=true')
    page.locator('#releaseCheck').click()
    page.locator('#releaseNote').filter(has_text='限制请求').wait_for(timeout=3000)
    page.locator('#checkDaily').uncheck()
    page.reload()
    page.locator('#srm-release').click()
    assert not page.locator('#checkDaily').is_checked()
    print('PASS daily release check, UTF-8 chunks, text-only notes, skip/later, preview order, open and rate limit')
    assert not errors,errors
    print('PASS original UI, picker state, toggle, negative ID, escape, hide, restore, close')
    browser.close()
