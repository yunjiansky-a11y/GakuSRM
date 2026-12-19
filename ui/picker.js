(() => {
  // The installed React app may mount or replace the footer after this script runs.
  const fixFooter=()=>{
    const el=document.querySelector('footer.footer span:first-child')
    if(el&&/^GakuSMM\s*·\s*Web UI$/.test(el.textContent.trim()))el.textContent='GakuSRM · Web UI'
  }
  fixFooter()
  const app=document.getElementById('root')
  if(app)new MutationObserver(fixFooter).observe(app,{childList:true,subtree:true,characterData:true})
  const web = window.chrome?.webview
  const host = document.createElement('div')
  document.body.append(host)
  const root = host.attachShadow({mode:'open'})
  root.innerHTML = `<style>
    :host{font:14px/1.5 "Microsoft YaHei UI",sans-serif;color:#eff4fc}
    *{box-sizing:border-box}
    button{cursor:pointer;border:1px solid #45546d;border-radius:7px;background:#273348;color:inherit;padding:6px 10px;font:inherit}
    button:hover,button:focus-visible{background:#385477}
    [hidden]{display:none!important} #paths button[aria-pressed=true]{border-color:#50d8c0;color:#80efdf}
    #open,aside{position:fixed;z-index:2147483000;right:14px;bottom:14px;box-shadow:0 6px 22px #0005}
    #open{color:#8cf3df;border-color:#437571}
    aside{width:min(400px,95vw);max-height:92vh;overflow:auto;background:#151e2c;border:1px solid #394961;padding:14px;border-radius:12px}
    header,section{display:flex;align-items:center;flex-wrap:wrap;gap:6px}
    header{justify-content:space-between;font-size:16px}
    input{accent-color:#50d8c0}
    label{display:block;margin-top:10px}
    p,small{color:#abc0d9;font-size:12px}
    output{display:block;margin:10px 0;color:#81ecd8;overflow-wrap:anywhere}
    h3{font-size:14px;border-top:1px solid #35465c;padding-top:10px}
    article{overflow-wrap:anywhere;padding:6px 0}
    article button{float:right;margin-left:8px;padding:2px 6px}
    small{display:block}
    #branchList{max-height:270px;overflow:auto;padding:3px}
    #branchList details{margin:2px 0 2px 8px;border:0;border-left:1px solid #344b64;padding:2px 0 2px 6px}
    #branchList button{padding:3px 6px;margin:2px;max-width:95%;overflow-wrap:anywhere;text-align:left}
    #branchList summary{white-space:normal;overflow-wrap:anywhere}
    #nudge{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:4px}
    #nudge button{padding:6px 0}
    #quick{position:fixed;right:14px;bottom:14px;display:flex;gap:5px;z-index:2147483000}
    #quick #open{position:static}
    aside.full{inset:var(--picker-top) 14px 12px;width:auto;max-height:none;background:#101827}
    #columns{display:grid;grid-template-columns:minmax(290px,1fr) minmax(280px,1fr);gap:20px}
    aside:not(.full) #columns{display:block}
    @media(max-width:690px){#columns{display:block}}
    section{margin:10px 0}
    details{padding:8px 0;color:#cad8ea}
    summary{cursor:pointer}
    input[type=color]{border:0;background:transparent;width:36px;height:26px;vertical-align:middle}
    button:disabled{opacity:.45;cursor:default}
    select{font:inherit;color:inherit;background:#19283b;border:1px solid #45546d;padding:6px;border-radius:7px}
    .studio{padding:10px 12px;border:1px solid #30445a;border-radius:9px;margin:10px 0;background:#111d2d}
    .studio summary{color:#86e7d6;cursor:pointer;font-weight:600}
    .studio fieldset{border:0;padding:0;margin:0;min-width:0}
    .studio section{gap:5px}
    .studio button{padding:5px 8px}
    .studio .steps{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px}
    .steps label{display:flex;align-items:center;gap:4px;padding:5px 6px;background:#1d2c40;border:1px solid #425269;border-radius:6px;color:#90e7de}
    .steps input{width:100%;min-width:0;background:transparent;border:0;color:#eef5ff;font:13px monospace;touch-action:none}
    .steps input:read-only{cursor:ew-resize;user-select:none}
    .steps label:focus-within{border-color:#7de6da}
    #backend{color:#89dacd}
    article{border-bottom:1px solid #253246}
    #quick button{background:#172437}
    </style>
    <div id="quick"><button id="open">实体拾取</button><button id="quickMute" hidden>隐藏描边</button><button id="quickUndo" hidden>撤销</button></div>
    <aside hidden><header><strong>实体拾取</strong><button id="close">收起</button></header>
    <div id="columns"><div><label><input type="checkbox" id="enabled"> 启用右键拾取和悬停预览</label>
    <details class="studio" id="studio"><summary>摄影棚 · 清场与纯色背景</summary>
      <section><button id="photoModel">只留此模型</button><button id="photoKeep">只留角色</button><button id="photoHide">隐藏角色</button></section>
      <small>只留角色会隐藏舞台、灯带和特效的渲染器，保留锁定项。Ctrl + Z 撤销清场。</small>
      <section><input type="color" aria-label="背景颜色" id="bgRGB" value="#00ff00"><button id="backdrop">应用底色</button><button id="resetBackdrop" disabled>恢复背景</button></section>
      <small id="bgState">应用底色会自动清场。恢复背景可撤回本次自动隐藏。</small>
    </details>
    <details class="studio" id="propTools"><summary>道具编辑 · 局部变换</summary>
      <small id="propInfo">单选一个静态道具部件</small>
      <section><button id="duplicate">复制道具 · Ctrl+D</button><button id="dropCopy" disabled>移除副本</button></section>
      <small>复制单个静态网格，沿父节点 X 偏移 0.25。移除副本不可撤销。</small>
      <section><label><input type="checkbox" id="handles"> 显示三轴手柄</label></section>
      <small>在游戏里右键拖动红 X、绿 Y、蓝 Z 轴，Shift 微调，Esc 取消。手柄用独立浮层显示。</small>
      <section><select id="operation" aria-label="变换方式"><option value="0">位置</option><option value="1">旋转 (°)</option><option value="2">缩放</option></select>
        <select id="space" aria-label="移动坐标系"><option value="0">父节点坐标</option><option value="1">世界坐标</option></select>
        <select id="snap" aria-label="吸附步长"></select></section>
      <div id="nudge"></div>
      <small id="nudgeHelp"></small>
      <fieldset disabled id="adjust">
        <small>单选 · 局部绝对值</small>
        <div id="axes" class="steps"></div>
        <section><button id="resetOne">还原当前</button></section>
      </fieldset>
      <section><button id="resetProps" disabled>还原全部道具</button></section>
      <small>左右拖动数值，按住 Shift 微调。单击输入，回车确认，Esc 取消。仅支持未合批的末级静态网格。</small>
    </details>
    <details id="hierarchy" class="studio"><summary>实体层级</summary>
      <section><button id="treeRefresh">刷新层级</button><small>展开节点，点击名称选中整组</small></section>
      <div id="branchList"></div>
    </details>
    <details class="studio" id="layouts"><summary>摄影棚布局</summary>
      <section><select id="layoutSlot" aria-label="布局槽位"><option value="1">布局 1</option><option value="2">布局 2</option><option value="3">布局 3</option></select>
      <button id="saveLayout">保存布局</button><button id="loadLayout">应用布局</button></section>
      <small id="layoutNote"></small>
      <small>保存副本、道具编辑值与显隐、手动隐藏项和已启用的底色。应用时叠加到当前场景，跳过路径不唯一的对象。底色单独恢复。</small>
    </details>
    <section><select id="filter" aria-label="拾取类型"><option value="0">全部网格</option><option value="1">蒙皮网格</option><option value="2">静态网格</option></select>
      <button id="selectFiltered" disabled>选中该类型</button></section>
    <small>过滤点选、悬停、框选和反选。被过滤的前景可穿透，已有选择保留。</small>
    <label><input type="checkbox" id="gpuPick"> GPU 核对重叠像素（实验性）</label>
    <section id="paths" role="group" aria-label="描边方式">
      <button id="worldLine" aria-pressed="true">实体描边</button>
      <button id="windowLine" aria-pressed="false">外部浮层</button>
      <small>Ctrl + 9 切换</small>
    </section>
    <small id="backend" role="status">等待描边状态</small>
    <section><button id="mute">隐藏描边</button><small>Ctrl + 0 · 保留选择</small></section>
    <details><summary>描边设置</summary>
      <section><label>选中 <input type="color" id="pickRGB" value="#39f3da"></label><label>悬停 <input type="color" id="hoverRGB" value="#ffd265"></label></section>
      <label>实体线宽 <input type="range" id="width" min="10" max="80" value="33"><span id="pixels">3.3 px</span></label>
      <label>浮层不透明度 <input type="range" id="opacity" min="10" max="100" value="100"><span id="percent">100%</span></label>
      <section><button id="defaults">恢复默认样式</button></section>
    </details>
    <section><button id="undo">撤销</button><button id="redo">重做</button><small>Ctrl + Z / Y · 显隐与变换</small></section>
    <section><button id="group">同一模型</button><button id="sameMesh">共用网格</button></section>
    <small>同一模型按模型节点或骨架扩选。共用网格可能跨多个实例，两者都只改变选择。</small>
    <section><select id="level" aria-label="扩选层级"><option value="1">父节点</option><option value="2">上两级</option><option value="3">上三级</option><option value="4">上四级</option></select><button id="expand">扩选同组</button><button id="lock">锁定选中</button></section>
    <small>单选部件后按层级扩选，核对列表再隐藏。锁定项会跳过点选和隐藏。</small>
    <details><summary>场景显隐预设</summary>
      <section><select id="slot" aria-label="预设槽位"><option value="1">预设 1</option><option value="2">预设 2</option><option value="3">预设 3</option></select>
      <button id="savePaths">保存隐藏项</button><button id="loadPaths">选中预设</button></section>
      <small>保存会覆盖当前槽位。按完整节点路径和类型匹配，跳过重名路径。选中后核对列表，再按隐藏。</small>
      <small id="presetStatus" role="status"></small>
    </details>
    <details><summary>操作说明</summary><p>右键点选或拖框，Shift 增减点选或追加框选。关闭模式后仍可用 Ctrl + 右键。默认金色为悬停，青色为选中。请核对选中列表再隐藏。游戏窗口中按 Delete 隐藏选中项，Ctrl + 8 恢复全部拾取隐藏项。包围盒候选仅供手动选择，可能包含遮挡物。</p></details>
    <section><button id="viewport">视口 · 自动</button></section><small>Ctrl + L 切换视口。选中角色部件时按住 Shift 预览其他对象。Ctrl + K 导出全图和选中遮罩。请切回游戏，结果保存到 plugins/GakuSRM-Masks。未读到的网格会跳过。</small>
    </div><div><output role="status"></output><div id="selected"></div><div id="candidates"></div><div id="hidden"></div><div id="locked"></div></div></div></aside>`
  const $ = s => root.querySelector(s)
  let seq=610000000, pending=0, sent=0, prev=''
  function send(method,params={}) {
    if(!web){$('output').textContent='需要 GakuLoader WebView2';return}
    const id=++seq
    web.postMessage({v:1,id,type:'request',method,params})
    return id
  }
  function refresh(){
    if(document.hidden || (pending && Date.now()-sent<2000)) return
    if(pending) $('output').textContent='面板通信超时，正在重试'
    sent=Date.now()
    pending=send('picker.state')
  }
  function command(action,target=0){ send('picker.command',{action,target});setTimeout(refresh,80) }
  function button(parent,text,action,id) {
    const b=document.createElement('button')
    b.textContent=text
    b.onclick=()=>command(action,id)
    parent.append(b)
  }
  for(const [key,title] of Object.entries({next:'下一候选',invert:'反选',clear:'清空选择',hide:'隐藏',show:'显示',solo:'仅显示选中',restore:'全部恢复',segment:'导出实例分割'}))
    button($('#viewport').parentElement,title,key)
  $('#viewport').onclick=()=>command('viewport')
  const aside=$('aside'), tab=document.createElement('button')
  tab.className='tab';tab.textContent='实体拾取';tab.id='srm-picker-tab'
  const style=document.createElement('style')
  style.textContent='.tabs{flex-wrap:wrap}.tabs.srm-active .tab:not(#srm-picker-tab){background:#111827!important;color:#94a3b8!important;border-color:#1f2937!important;box-shadow:none!important}.tabs #srm-picker-tab.active{background:#153039;color:#80efdf;border-color:#50d8c0}'
  document.head.append(style)
  function fit(){
    if(aside.classList.contains('full'))aside.style.setProperty('--picker-top',Math.ceil(tab.parentElement.closest('.header')?.getBoundingClientRect().bottom||tab.getBoundingClientRect().bottom)+10+'px')
  }
  function show(open,full=false){
    aside.hidden=!open
    $('#quick').hidden=open
    aside.classList.toggle('full',full)
    tab.classList.toggle('active',full)
    tab.parentElement?.classList.toggle('srm-active',full)
    tab.setAttribute('aria-pressed',String(full))
    if(open){fit();refresh()}
  }
  function mount(){
    const tabs=app?.querySelector('.tabs')
    if(!tabs||tabs.contains(tab))return
    tabs.append(tab)
    tabs.addEventListener('click',e=>{if(!tab.contains(e.target))show(false)})
    if(!aside.hidden)show(true,true)
  }
  if(app)new MutationObserver(mount).observe(app,{childList:true,subtree:true})
  mount()
  window.addEventListener('resize',fit)
  tab.onclick=()=>show(true,true)
  $('#open').onclick=()=>show(true)
  $('#close').onclick=()=>show(false)
  for(const id of ['lock','undo','redo','mute'])$('#'+id).onclick=()=>command(id)
  $('#quickMute').onclick=()=>command('mute')
  $('#quickUndo').onclick=()=>command('undo')
  let propTarget=0
  for(const key of ['photoKeep','photoHide','resetBackdrop','resetProps'])$('#'+key).onclick=()=>command(key)
  $('#photoModel').onclick=()=>command('photoModel',propTarget)
  $('#backdrop').onclick=()=>{
    command('backdrop',parseInt($('#bgRGB').value.slice(1),16))
  }
  $('#resetOne').onclick=()=>{if(propTarget)command('resetProps',propTarget)}
  $('#duplicate').onclick=()=>command('duplicate',propTarget)
  $('#dropCopy').onclick=()=>command('dropCopy',propTarget)
  $('#treeRefresh').onclick=()=>command('tree')
  $('#hierarchy').ontoggle=()=>command($('#hierarchy').open?'tree':'treeClose')
  let lastTree=''
  function showTree(rows){
    const key=JSON.stringify(rows)
    if(key===lastTree)return
    lastTree=key
    const root=$('#branchList'), nodes=new Map(), parents=new Set(rows.map(r=>r[1]))
    root.replaceChildren()
    for(const [id,parent,name] of rows){
      const block=nodes.get(parent)||root
      const button=document.createElement('button')
      button.textContent=name+' #'+id
      button.onclick=e=>{e.preventDefault();command('branch',id)}
      if(parents.has(id)){
        const d=document.createElement('details'), title=document.createElement('summary')
        title.append(button);d.append(title);block.append(d);nodes.set(id,d)
      }else block.append(button)
    }
  }
  const increments=[[.01,.05,.1,.25,.5,1],[1,5,15,30,45,90],[.01,.05,.1,.25,.5,1]]
  let steps=[0,0,0],prevStep=''
  function stepView(){
    const k=Number($('#operation').value),key=k+':'+steps[k]
    $('#space').disabled=k!==0
    if(key===prevStep)return
    prevStep=key
    const menu=$('#snap')
    menu.replaceChildren(new Option('吸附关','0'),...increments[k].map(n=>new Option('步长 '+n+(k===1?'°':''),String(n))))
    menu.value=String(steps[k])
    $('#nudgeHelp').textContent='单选或多选每次调整 '+(steps[k]||(k===1?5:.05))+(k===1?'°':'')+'。'+(k===0?'坐标系影响步进与手柄。':'各自按局部轴调整。')
  }
  $('#space').onchange=e=>command('world',Number(e.target.value))
  $('#snap').onchange=e=>{
    const k=Number($('#operation').value)
    steps[k]=Number(e.target.value);stepView();command('step'+k,Math.round(steps[k]*1000))
  }
  for(const [axis,n] of ['X','Y','Z'].entries())for(const sign of ['-','+']){
    const b=document.createElement('button')
    b.textContent=n+sign;b.onclick=()=>command('nudge'+$('#operation').value+axis+sign)
    $('#nudge').append(b)
  }
  let local=null
  const editors=[]
  function renderAxes(){
    const k=Number($('#operation').value)
    for(const [i,input] of editors.entries()){
      if(input.busy)continue
      const value=local?.[k]?.[i]
      input.value=Number.isFinite(value)?String(value):'—'
      input.disabled=!Number.isFinite(value)
    }
  }
  function updateHandles(){
    command('handles',$('#handles').checked?Number($('#operation').value)+1:0)
  }
  $('#handles').onchange=updateHandles
  $('#operation').onchange=()=>{stepView();renderAxes();if($('#handles').checked)updateHandles()}
  for(const [i,axis] of ['X','Y','Z'].entries()){
    const label=document.createElement('label'), input=document.createElement('input')
    label.textContent=axis
    input.type='text';input.inputMode='decimal';input.readOnly=true
    input.setAttribute('aria-label',axis)
    label.append(input);$('#axes').append(label);editors.push(input)
    let start=0,x=0,id=0,k=0,drag=false,last=0
    function sendAxis(n,final){
      if(!id||id!==propTarget||!Number.isFinite(n))return
      const action='prop'+k+i+'='+n.toFixed(6)
      if(final)command(action,id)
      else send('picker.command',{action,target:id})
    }
    function finish(commit){
      if(!input.busy)return
      const n=input.value.trim()
      if(commit&&n&&Number.isFinite(Number(n)))sendAxis(Number(n),true)
      else if(drag)sendAxis(start,true)
      if(drag)send('picker.command',{action:'propEnd',target:id})
      input.busy=false;input.readOnly=true;drag=false
      if(!commit||!n||!Number.isFinite(Number(n)))renderAxes()
    }
    input.onpointerdown=e=>{
      if(e.button!==0||input.busy||!input.readOnly)return
      e.preventDefault();input.focus();input.setPointerCapture(e.pointerId)
      id=propTarget;k=Number($('#operation').value);x=e.clientX
      start=Number(input.value);input.busy=true;last=0
    }
    input.onpointermove=e=>{
      if(!input.hasPointerCapture(e.pointerId)||!input.busy)return
      const dx=e.clientX-x
      if(!drag&&Math.abs(dx)<3)return
      if(!drag)send('picker.command',{action:'propBegin',target:id})
      drag=true
      const delta=dx*[.01,.5,.01][k]*(e.shiftKey ? .1 : 1)
      const value=start+(steps[k]?Math.round(delta/steps[k])*steps[k]:delta)
      input.value=String(+value.toFixed(6))
      if(performance.now()-last>=33){sendAxis(value,false);last=performance.now()}
    }
    input.onpointerup=e=>{
      if(!input.busy||!input.hasPointerCapture(e.pointerId))return
      if(drag)finish(true)
      else {input.readOnly=false;input.focus();input.select()}
    }
    input.onpointercancel=()=>finish(false)
    input.onblur=()=>finish(!input.readOnly)
    input.onkeydown=e=>{
      if(e.key==='Escape'||e.key==='Enter'){
        e.preventDefault();finish(e.key==='Enter');input.blur()
      }
    }
  }
  $('#filter').onchange=e=>command('filter',Number(e.target.value))
  $('#gpuPick').onchange=e=>command('gpuPick',Number(e.target.checked))
  for(const id of ['group','sameMesh','selectFiltered'])$('#'+id).onclick=()=>command(id)
  $('#expand').onclick=()=>command('expand',Number($('#level').value))
  const defaults={pickRGB:'#39f3da',hoverRGB:'#ffd265',width:'33',opacity:'100'}
  function apply(key,value,save){
    const isWidth=key==='width',alpha=key==='opacity'
    if(alpha?!/^([1-9]\d|100)$/.test(value):isWidth?!/^([1-7]\d|80)$/.test(value):!/^#[0-9a-f]{6}$/i.test(value))return
    $('#'+key).value=value
    if(isWidth)$('#pixels').textContent=Number(value)/10+' px'
    if(alpha)$('#percent').textContent=value+'%'
    command(key,(isWidth||alpha)?Number(value):parseInt(value.slice(1),16))
    if(save)try{localStorage.setItem('GakuSRM.'+key,value)}catch{}
  }
  for(const key in defaults){
    $('#'+key).onchange=e=>apply(key,e.target.value,true)
    try{const v=localStorage.getItem('GakuSRM.'+key);if(v)apply(key,v,false)}catch{}
  }
  $('#opacity').oninput=e=>$('#percent').textContent=e.target.value+'%'
  let layoutRequest=null
  const layoutKey=()=>'GakuSRM.layout.v1.'+$('#layoutSlot').value
  const layoutNote=t=>$('#layoutNote').textContent=t
  function describeLayout(){
    try{
      const entry=JSON.parse(localStorage.getItem(layoutKey()))
      layoutNote(entry?.data?'保存于 '+entry.time:'空槽位')
    }catch{layoutNote('无法读取布局')}
  }
  $('#layoutSlot').onchange=describeLayout
  describeLayout()
  $('#saveLayout').onclick=()=>{
    if(layoutRequest||saveRequest)return
    layoutRequest={id:Math.floor(Math.random()*100000000)+1,key:layoutKey()}
    layoutNote('正在读取布局…')
    command('saveLayout',layoutRequest.id)
    const req=layoutRequest
    setTimeout(()=>{if(layoutRequest===req){layoutRequest=null;layoutNote('保存超时，请重试')}},8000)
  }
  $('#loadLayout').onclick=()=>{
    try{
      const data=JSON.parse(localStorage.getItem(layoutKey()))?.data
      if(typeof data!=='string'||data.length>60000||!/^L1;[-0-9a-fCHV:.,;]+$/.test(data))return layoutNote('布局为空或不可读')
      command('layout:'+data)
      layoutNote('已请求应用布局 '+$('#layoutSlot').value+'，请查看操作结果')
    }catch{layoutNote('无法读取布局')}
  }
  let saveRequest=null
  const slot=()=>'GakuSRM.preset.'+$('#slot').value
  const note=text=>$('#presetStatus').textContent=text
  $('#savePaths').onclick=()=>{
    if(layoutRequest)return
    saveRequest={id:Math.floor(Math.random()*100000000)+1,key:slot()}
    note('正在读取隐藏项…')
    command('savePaths',saveRequest.id)
  }
  $('#slot').onchange=()=>note('')
  $('#loadPaths').onclick=()=>{
    try{
      const data=localStorage.getItem(slot())
      if(!data||data.length>60000||!/^(?:[0-9a-f]+,)+$/.test(data))return note('当前预设为空或不可读')
      command('loadPaths:'+data);note('仅更新选择，未改变显隐')
    }catch{note('无法读取本地预设')}
  }
  $('#width').oninput=e=>$('#pixels').textContent=Number(e.target.value)/10+' px'
  $('#defaults').onclick=()=>Object.entries(defaults).forEach(([k,v])=>apply(k,v,true))
  $('#worldLine').onclick=()=>command('worldLine')
  $('#windowLine').onclick=()=>command('windowLine')
  $('#enabled').onchange=e=>command(e.target.checked?'on':'off')
  function list(name,title,items) {
    const area=$('#'+name), heading=document.createElement('h3')
    if((name==='locked'||name==='candidates')&&!items.length){area.replaceChildren();return}
    heading.textContent=title+' · '+items.length
    area.replaceChildren(heading)
    for(const item of items) {
      const row=document.createElement('article')
      const hidden=name==='hidden'
      if(name==='locked')button(row,'解锁','unlock',item.id)
      else if(name==='candidates')button(row,'选取','candidate',item.id)
      else button(row,hidden?'恢复':'移除',hidden?'one':'remove',item.id)
      const info=document.createElement('small')
      info.textContent=[item.name,'#'+item.id,item.type,'父节点 '+(item.parent||'根'),item.candidate?'仅包围盒':item.hidden?'拾取已隐藏':item.visible?'可见':'当前不可见',item.blocked?'受保护':''].filter(Boolean).join(' · ')
      row.append(document.createTextNode(item.label||item.name),info)
      area.append(row)
    }
  }
  web?.addEventListener('message',e=>{
    let m=e.data
    if(typeof m==='string'){try{m=JSON.parse(m)}catch{return}}
    if(!pending || m?.id!==pending || m.type!=='response')return
    pending=0
    if(!m.ok || !Array.isArray(m.result?.items)){$('output').textContent='请检查 GakuSRM DLL 版本';return}
    const {mode,items,status,paths,saveToken}=m.result
    if(layoutRequest&&layoutRequest.id===saveToken){
      try{
        if(paths?.startsWith('L1;')){
          localStorage.setItem(layoutRequest.key,JSON.stringify({data:paths,time:new Date().toLocaleString()}))
          layoutNote('布局 '+layoutRequest.key.slice(-1)+' 已保存')
        }else layoutNote('未保存，原槽位未改动')
      }catch{layoutNote('写入布局失败')}
      layoutRequest=null;command('saved')
    }
    if(saveRequest&&saveRequest.id===saveToken){
      try{
        if(paths){
          localStorage.setItem(saveRequest.key,paths)
          note('预设 '+saveRequest.key.slice(-1)+' 已保存 '+(paths.split(',').length-1)+' 项')
        }else note('没有可保存的唯一隐藏项，原预设已保留')
      }catch{note('写入失败，请检查浏览器存储')}
      saveRequest=null
      command('saved')
    }
    $('#viewport').textContent='视口 · '+(['自动','Live 40:17','原始'][m.result.liveMode]||'自动')
    $('#worldLine').setAttribute('aria-pressed',String(!!m.result.gameLine))
    $('#windowLine').setAttribute('aria-pressed',String(!m.result.gameLine))
    $('#backend').textContent=m.result.lineInfo||'未收到绘制状态，请检查 DLL 版本'
    $('#enabled').checked=mode
    if(Number.isInteger(m.result.handleMode)){
      $('#handles').checked=!!m.result.handleMode
      if(m.result.handleMode)$('#operation').value=String(m.result.handleMode-1)
    }
    $('#mute').textContent=$('#quickMute').textContent=m.result.muted?'显示描边':'隐藏描边'
    $('#quickMute').hidden=!mode&&!m.result.muted&&!items.some(x=>x.selected)
    $('#undo').disabled=$('#quickUndo').hidden=!m.result.undo
    $('#redo').disabled=!m.result.redo
    $('#gpuPick').checked=!!m.result.gpuPick
    $('#filter').value=String(m.result.filter||0)
    $('#selectFiltered').disabled=!m.result.filter
    $('#group').disabled=$('#sameMesh').disabled=$('#expand').disabled=items.filter(x=>x.selected).length!==1
    const picked=items.filter(x=>x.selected)
    const single=picked.length===1?picked[0]:null
    if(Array.isArray(m.result.tree))showTree(m.result.tree)
    if(Array.isArray(m.result.steps))steps=m.result.steps.map(v=>+v.toFixed(4))
    if(typeof m.result.world==='boolean')$('#space').value=m.result.world?'1':'0'
    stepView()
    $('#duplicate').disabled=!single||single.type!=='MeshRenderer'||single.locked||single.hidden||single.name.startsWith('GakuSRM.Copy_')
    $('#dropCopy').disabled=!single?.name.startsWith('GakuSRM.Copy_')||single.locked
    for(const button of $('#nudge').children)button.disabled=!picked.length||picked.length>128
    const previous=propTarget
    propTarget=single?.id||0
    local=m.result.transform?.id===propTarget?m.result.transform.values:null
    if(previous!==propTarget||!local)for(const input of editors)if(input.busy)input.blur()
    renderAxes()
    $('#photoModel').disabled=!single||!single.visible
    $('#adjust').disabled=!single||single.type!=='MeshRenderer'||single.locked
    $('#propInfo').textContent=single?(single.label||single.name)+' #'+single.id:picked.length?'已选 '+picked.length+' 项 · 用下方轴按钮批量调整':'单选一个静态道具部件'
    if(single&&single.type!=='MeshRenderer')$('#propInfo').textContent+=' · 请改选静态网格'
    else if(single?.locked)$('#propInfo').textContent+=' · 请先解锁'
    else if(single?.blocked)$('#propInfo').textContent+=' · 受保护'
    $('#resetProps').disabled=!m.result.propCount
    $('#resetProps').textContent='还原全部道具 · '+(m.result.propCount||0)
    $('#resetBackdrop').disabled=!m.result.backgroundOn
    $('#bgState').textContent=m.result.backgroundOn?'纯色清屏已启用。换色后重新应用即可。':'应用底色会自动清场。恢复背景可撤回本次自动隐藏。'
    $('#lock').disabled=!items.some(x=>x.selected)
    $('output').textContent=status||'等待点选'
    const key=JSON.stringify(items)
    if(prev===key)return
    prev=key
    list('locked','已锁定',items.filter(x=>x.locked))
    list('selected','选中对象',items.filter(x=>x.selected))
    list('candidates','包围盒候选 · 需核对',items.filter(x=>x.candidate&&!x.selected&&!x.hidden).sort((a,b)=>a.rank-b.rank))
    list('hidden','隐藏对象',items.filter(x=>x.hidden))
  })
  setInterval(()=>{if(!aside.hidden||Date.now()-sent>=1000)refresh()},300)
})()
