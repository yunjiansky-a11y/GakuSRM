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
    #backend{color:#89dacd}
    article{border-bottom:1px solid #253246}
    #quick button{background:#172437}
    </style>
    <div id="quick"><button id="open">实体拾取</button><button id="quickMute" hidden>隐藏描边</button><button id="quickUndo" hidden>撤销</button></div>
    <aside hidden><header><strong>实体拾取</strong><button id="close">收起</button></header>
    <div id="columns"><div><label><input type="checkbox" id="enabled"> 启用右键拾取和悬停预览</label>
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
    <section><button id="undo">撤销</button><button id="redo">重做</button><small>Ctrl + Z / Y · 仅显隐</small></section>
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
  let saveRequest=null
  const slot=()=>'GakuSRM.preset.'+$('#slot').value
  const note=text=>$('#presetStatus').textContent=text
  $('#savePaths').onclick=()=>{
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
    $('#mute').textContent=$('#quickMute').textContent=m.result.muted?'显示描边':'隐藏描边'
    $('#quickMute').hidden=!mode&&!m.result.muted&&!items.some(x=>x.selected)
    $('#undo').disabled=$('#quickUndo').hidden=!m.result.undo
    $('#redo').disabled=!m.result.redo
    $('#gpuPick').checked=!!m.result.gpuPick
    $('#filter').value=String(m.result.filter||0)
    $('#selectFiltered').disabled=!m.result.filter
    $('#group').disabled=$('#sameMesh').disabled=$('#expand').disabled=items.filter(x=>x.selected).length!==1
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
