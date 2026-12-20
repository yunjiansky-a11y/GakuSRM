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
    :host{font:13px/1.55 "Microsoft YaHei UI",sans-serif;--mint:#7ae6cf;--edge:#2b3b50;--soft:#a8bcd1;color:#e9f1fa;color-scheme:dark}
    aside,aside.full{background:#0d1623;padding:14px 16px;border:1px solid var(--edge);border-radius:14px;scrollbar-gutter:stable}
    aside.full{display:flex;flex-direction:column;gap:12px;overflow:hidden;inset:var(--picker-top) 16px 14px}
    header{gap:8px;padding-bottom:10px;border-bottom:1px solid var(--edge)}
    header strong{font-size:17px;letter-spacing:.4px}
    header span{font-size:11px;color:var(--mint);background:#163339;padding:3px 8px;border-radius:5px;margin-right:auto}
    button,select,.studio button{padding:6px 10px;border:1px solid #34485f;background:#1a293d;border-radius:7px;font:inherit;transition:background .12s,border-color .12s}
    button:enabled:hover,summary:hover{color:#bcfff0;border-color:#4b978e}
    button:enabled:hover{background:#203e48}
    button:disabled{opacity:.42}
    button.primary,#backdrop,#paint,#useImage,#actorArm,#loadLayout{background:#83e5d1;color:#0c2828;border-color:transparent;font-weight:600}
    button.primary:hover,#backdrop:hover,#paint:hover,#useImage:hover,#actorArm:hover,#loadLayout:hover{background:#a3f3e3;color:#0c2828}
    #dropCopy:enabled{color:#ffb7af}
    select{max-width:100%;min-width:0}
    #columns{gap:14px;grid-template-columns:minmax(330px,1.1fr) minmax(270px,1fr);min-height:0;flex:1}
    .full #tools,.full #inspect{overflow:auto;scrollbar-width:thin;scrollbar-color:#364960 transparent;min-width:0;padding-right:5px}
    #inspect{background:#111e2e;border-radius:11px;padding:12px 14px;border:1px solid var(--edge)}
    #tools>label:first-child{display:flex;align-items:center;gap:8px;padding:10px;background:#132b34;color:#9cf1dd;border-radius:9px;margin:0 0 10px}
    #tools>details{border:1px solid var(--edge);background:#121f30;border-radius:10px;padding:10px 12px;margin:7px 0}
    #tools>details>summary{font-size:14px;color:#deebf9;font-weight:600;list-style:none;display:flex;align-items:center;gap:9px}
    #tools>details>summary:before{content:"";width:7px;height:7px;border:solid #829ab4;border-width:0 1.5px 1.5px 0;transform:rotate(-45deg);margin:0 3px}
    #tools>details[open]{border-color:#406e72;background:#142436}
    #tools>details[open]>summary{color:var(--mint);padding-bottom:9px;border-bottom:1px solid #2b4352;margin-bottom:9px}
    #tools>details[open]>summary:before{transform:rotate(45deg);border-color:var(--mint)}
    small{color:#9bb0c8;line-height:1.65;overflow-wrap:anywhere}
    #tools details small{margin-top:5px}
    h3{font-size:13px;border:0;margin:14px 0 7px;padding:0;color:#c8d9ed}
    article{background:#19293d;border:1px solid #293e57;padding:10px;border-radius:9px;margin:6px 0;font-size:14px}
    article button{font-size:12px;border:0;background:#253a50;color:var(--mint)}
    article small{padding-top:4px}
    output{background:#102e33;border:1px solid #255052;color:#a1efe1;padding:9px 11px;border-radius:8px;margin:0 0 10px}
    #inspectTop{position:sticky;top:-12px;background:#111e2e;z-index:2;padding:10px 0 4px;border-bottom:1px solid var(--edge)}
    #entitySearch{width:100%;padding:7px 9px;border-radius:6px;color:inherit;background:#0e1928;border:1px solid #30455d;font:inherit;margin-top:8px}
    #inspectTop section{margin:6px 0}
    #inspectTop button{font-size:12px;padding:5px 9px}
    .emptyNote{border:1px dashed #31445a;border-radius:8px;padding:15px;text-align:center;color:#8fa5be}
    input[type=color]{width:42px;height:31px;padding:0;cursor:pointer}
    input[type=range]{flex:1;min-width:70px;max-width:100%}
    .rangeRow{display:flex;align-items:center;gap:10px;margin-top:7px}
    .rangeRow span{font-variant-numeric:tabular-nums;color:var(--mint);min-width:46px;text-align:right}
    #preview{display:block;width:100%;border-radius:8px;margin:10px 0;background:#0a1420}
    #photoFile{display:block;max-width:100%;font-size:12px}
    #keyGrid{display:grid;grid-template-columns:repeat(auto-fit,minmax(140px,1fr));gap:5px}
    #keyGrid label{display:flex;align-items:center;justify-content:space-between;gap:4px;margin:3px 0}
    #keyGrid{grid-template-columns:repeat(auto-fit,minmax(182px,1fr))}
    #keyGrid input{font:12px "Segoe UI",sans-serif;border:1px solid #40536b;border-radius:7px;text-align:center;background:#0e1c2e;color:#c8dfed;padding:7px 3px;width:116px;cursor:pointer}
    #keyGrid input:focus{outline:1px solid #83e5d1;color:#83e5d1}
    #actorList{max-width:100%}
    .modeHint{color:#a2dfd2}
    #jump{display:flex;gap:5px;flex-wrap:wrap}
    #jump button{background:transparent;font-size:12px;padding:4px 8px}
    aside:not(.full) #jump{display:none}
    aside:not(.full) #inspect{margin-top:10px}
    @media(max-width:690px){aside.full{display:block;overflow:auto;inset:var(--picker-top) 6px 6px;padding:9px}.full #tools,.full #inspect{overflow:visible;padding:8px}#jump{display:none}#columns{display:block}#inspectTop{position:static}}
    #jump button.active{background:#1b4247;color:#9ef4e3;border-color:#406e72}
    #tools>details{scroll-margin-top:4px}
    .full #inspect{padding-right:12px}
    aside:not(.full) #columns{display:flex;flex-direction:column;gap:8px}
    aside:not(.full) #inspect{order:-1;max-height:32vh;overflow:auto;margin-top:0}
    aside:not(.full) #inspectTop{position:static}
    @media(max-width:690px){.full #columns{display:flex;flex-direction:column;gap:8px}.full #inspect{order:-1;max-height:35vh;overflow:auto}}
    #quick{right:var(--pad,16px);bottom:9px}
    #quick button{font-size:12px;padding:4px 9px;box-shadow:none}
    #quick #open{background:#163a3b;border-color:#356860}
    aside.full{box-shadow:none}
    header strong{font-size:15px}
    #jump button{border-color:transparent;color:#b8cbe0;font-size:13px}
    #jump button.active{color:#9df7e2}
    #jump{gap:2px}
    #tools>label:first-child:not(:has(:checked)){background:#152337;color:#becfe3}
    #tools>label:first-child input{appearance:none;flex:none;width:31px;height:17px;background:#47596d;border-radius:12px;margin:0;cursor:pointer}
    #tools>label:first-child input:before{content:"";display:block;margin:3px;width:11px;height:11px;background:white;border-radius:50%}
    #tools>label:first-child input:checked{background:#79e5cd}
    #tools>label:first-child input:checked:before{transform:translateX(14px);background:#103032}
    :host([compact]) aside{padding:8px}
    :host([compact]) #tools>details,:host([compact]) article{padding:6px 9px;margin:4px 0}
    :host([compact]) button,:host([compact]) select{padding:4px 7px}
    :host([compact]) section{margin:6px 0}
    :host([compact]) #nudge button{padding:4px 0}
    @media(max-width:690px){
      .full #jump{display:flex;flex-wrap:nowrap;overflow:auto;order:4;width:100%;scrollbar-width:thin}
      #jump button{white-space:nowrap;flex:auto;padding:4px 6px}
      .full header{position:sticky;top:-10px;z-index:3;background:#0d1623;padding:7px 0;gap:4px}
      #tools>details{scroll-margin-top:90px}
      #quick{right:9px}
      aside:not(.full){right:6px;bottom:6px}
    }
    </style>
    <div id="quick"><button id="open">实体拾取</button><button id="quickMute" hidden>隐藏描边</button><button id="quickUndo" hidden>撤销</button></div>
    <aside hidden><header><strong>实体拾取</strong><span id="stats">等待场景</span><nav id="jump"></nav><button id="close">收起</button></header>
    <div id="columns"><div id="tools"><label><input type="checkbox" id="enabled"> 启用右键拾取和悬停预览</label>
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
        <small class="modeHint" id="valueMode">单选 · 局部绝对值</small>
        <div id="axes" class="steps"></div>
        <section><button id="resetOne">还原当前</button></section>
      </fieldset>
      <section><button id="resetProps" disabled>还原全部道具</button></section>
      <small>左右拖动数值，按住 Shift 微调。单击输入，回车确认，Esc 取消。仅支持未合批的末级静态网格。</small>
    </details>
    <details class="studio" id="material"><summary>道具材质</summary>
      <section><select id="finishMode" aria-label="着色方式"><option value="solid">纯色覆盖 · 无光照</option><option value="texture">保留纹理 · 染色</option></select></section>
      <section>颜色 <input type="color" id="tint" value="#38c7ed" aria-label="基础色"> 发光 <input type="color" id="emission" value="#ffd5a0" aria-label="发光色"></section>
      <label class="rangeRow">不透明度<input id="alpha" type="range" min="0" max="100" value="100"><span></span></label>
      <label class="rangeRow">发光强度<input id="power" type="range" min="0" max="800" step="10" value="0"><span></span></label>
      <section><button id="paint">应用材质</button><button id="unpaint">还原当前</button><button id="clearPaint">还原全部</button></section>
      <small>纯色覆盖不受原贴图影响，发光色会叠加到基础色。染色模式保留纹理。仅修改首个材质槽，透明和光晕取决于着色器。</small>
    </details>
    <details class="studio" id="pictures"><summary>图片与渐变背景</summary>
      <section><select id="pictureType" aria-label="背景来源"><option value="photo">本地图片</option><option value="gradient">双色渐变</option></select>
      <input type="color" id="fromColor" value="#4769b3" aria-label="上方底色"><input type="color" id="toColor" value="#e5a8ca" aria-label="下方底色"></section>
      <input type="file" id="photoFile" accept="image/png,image/jpeg">
      <canvas id="preview" width="1280" height="720"></canvas>
      <label class="rangeRow">缩放<input id="zoom" type="range" min="20" max="400" value="100"><span></span></label>
      <label class="rangeRow">水平<input id="panX" type="range" min="-100" max="100" value="0"><span></span></label>
      <label class="rangeRow">垂直<input id="panY" type="range" min="-100" max="100" value="0"><span></span></label>
      <label class="rangeRow">旋转<input id="angle" type="range" min="-180" max="180" value="0"><span></span></label>
      <section><button id="useImage">应用背景</button><button id="fitImage">重置构图</button><button id="clearImage">恢复场景</button></section>
      <small id="photoNote">本地处理 PNG / JPG，应用后会自动清场。图片不写入布局。</small>
    </details>
    <details class="studio" id="actors"><summary>角色整体变换</summary>
      <section><button id="actorArm">绑定选中角色</button><button id="actorOff">退出编辑</button></section>
      <section hidden id="actorCandidates"><select id="actorList" aria-label="角色候选父节点"></select><button id="bindParent">绑定此节点</button></section>
      <small id="actorState">单选身体或头发，再绑定角色。仅在可识别独立角色层级时启用。</small>
      <fieldset id="poseControls" disabled>
        <section id="poseMove"></section><section id="poseOther"></section>
        <section><select id="poseHandle" aria-label="角色手柄"><option value="0">手柄关闭</option><option value="1">移动手柄</option><option value="2">旋转手柄</option><option value="3">缩放手柄</option></select><button id="actorReset">还原当前角色</button></section>
      </fieldset>
      <section><button id="actorAll">还原所有角色</button></section>
      <small>各角色单独调整，使用道具编辑中的步长。若动画接管属性，不会持续强制覆盖。角色变换单独还原。</small>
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
    <details class="studio" id="shortcuts"><summary>快捷键管理</summary><div id="keyGrid"></div>
    <section><button id="keySave" class="primary">保存键位</button><button id="keyReset">恢复默认</button></section><small id="keyWarning" role="alert" hidden style="color:#ffb7af"></small><small id="keyNote"></small></details>
    <details><summary>操作说明</summary><p>右键点选或拖框，Shift 增减点选或追加框选。关闭模式后仍可用 Ctrl + 右键。默认金色为悬停，青色为选中。请核对选中列表再隐藏。游戏窗口中按 Delete 隐藏选中项，可在快捷键管理中查看恢复键。包围盒候选仅供手动选择，可能包含遮挡物。</p></details>
    <section><button id="viewport">视口 · 自动</button></section><small>Ctrl + L 切换视口。选中角色部件时按住 Shift 预览其他对象。Ctrl + K 导出全图和选中遮罩。请切回游戏，结果保存到 plugins/GakuSRM-Masks。未读到的网格会跳过。</small>
    </div><div id="inspect"><div id="inspectTop"><output role="status"></output><button hidden id="queueWarning" role="alert" title="点击关闭">操作队列已满，有操作未执行。请核对当前状态后重试。 ×</button></div><input type="search" id="entitySearch" placeholder="筛选列表 · 名称、实例 ID 或父节点" aria-label="筛选实体列表"><div id="selected"></div><div id="candidates"></div><div id="hidden"></div><div id="locked"></div></div></div></aside>`
  const $ = s => root.querySelector(s)
  let seq=610000000, pending=0, sent=0, revision=0, prev=''
  function send(method,params={}) {
    if(!web){$('output').textContent='需要 GakuLoader WebView2';return}
    const id=++seq
    web.postMessage({v:1,id,type:'request',method,params})
    return id
  }
  function refresh(){
    if(document.hidden || (pending && Date.now()-sent<2000)) return
    if(pending){revision=0;$('output').textContent='面板通信超时，正在重试'}
    sent=Date.now()
    pending=send('picker.state',{revision})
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
  // Keep the installed React controls intact. Only the plugin-owned buttons are mounted here.
  const icon=path=>'url("data:image/svg+xml,'+encodeURIComponent('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="black" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="'+path+'"/></svg>')+'")'
  const icons=[
    'M3 7l9-5 9 5v10l-9 5-9-5z M3 7l9 5 9-5M12 12v10',
    'M3 10v4m4-8v12m5-15v18m5-14v10m4-8v6',
    'M3 4h18M7 2v4m5-4v4m5-4v4M3 10h10v4H3zM10 17h11v4H10z',
    'M3 9V4h5m8 0h5v5m0 6v5h-5m-8 0H3v-5M12 8a4 4 0 1 0 .01 0'
  ]
  const density=document.createElement('button')
  density.id='srm-density';density.type='button'
  density.title='紧凑布局 · 缩小列表和工具间距'
  density.setAttribute('aria-label','紧凑布局')
  function compact(on){
    document.documentElement.classList.toggle('srm-compact',on)
    host.toggleAttribute('compact',on)
    density.setAttribute('aria-pressed',String(on))
    requestAnimationFrame(fit)
  }
  let dense=false
  try{dense=localStorage.getItem('GakuSRM.compact')==='1'}catch{}
  compact(dense)
  density.onclick=()=>{
    compact(!host.hasAttribute('compact'))
    try{localStorage.setItem('GakuSRM.compact',host.hasAttribute('compact')?'1':'0')}catch{}
  }
  style.textContent=`
    :root{--bg:#0b111c;--panel:#111c2b;--panel-2:#162436;--border:#27384c;--border-soft:#466179;--accent:#76e3cb;--accent-soft:#183e42;--green:#75e2bb;--red:#ff988e;--text:#ebf1f9;--muted:#a1b4cb;--pad:16px;--gap:11px;--btn:34px;--cell:8px}
    :root.srm-compact{--pad:10px;--gap:6px;--btn:29px;--cell:4px}
    .app{gap:var(--gap);padding:12px var(--pad) 6px;font:13px/1.45 "Segoe UI","Microsoft YaHei UI",sans-serif;font-variant-numeric:tabular-nums}
    .app:has(.tabs.srm-active)>:not(.header){display:none}
    .header{flex:none;gap:10px;border-bottom:1px solid #253548;padding-bottom:var(--gap)}
    .header>div:first-child{margin-right:auto}
    .header h1{display:flex;align-items:center;gap:10px;font:700 20px "Segoe UI",sans-serif;letter-spacing:-.5px}
    .header h1:before{content:"";width:29px;height:29px;background:linear-gradient(135deg,#a9ffe6,#47cbbf);clip-path:polygon(50% 0,100% 24%,50% 49%,0 24%,0 36%,50% 61%,100% 36%,100% 49%,50% 74%,0 49%,0 62%,50% 87%,100% 62%,100% 75%,50% 100%,0 75%,0 24%)}
    .header p{display:none}
    .app button:not(.disclosure,.clip-close,.tiny),.app .toolbar select,.app .toolbar input:not([type=checkbox],[type=range]){
      min-height:var(--btn);font:inherit;padding:5px 11px;border-radius:7px}
    .app button{transition:background .12s,border-color .12s,color .12s}
    .app button:focus-visible,.app input:focus-visible,.app select:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
    .app input{accent-color:var(--accent)}
    .app input[type=checkbox]{cursor:pointer;width:14px;height:14px;margin:0 2px}
    .app button:disabled{opacity:.48}
    .app button:enabled:hover{background:#203949;border-color:#4b837e;color:#c5fff4}
    .app button.primary:enabled{background:var(--accent);border-color:transparent;color:#092824;font-weight:600}
    .app button.primary:enabled:hover{background:#acffeb}
    #srm-float{white-space:nowrap;color:#a7eadd;font-size:13px}
    #srm-float[aria-pressed=true]{background:#18423d;border-color:#53978d;color:#aeffec}
    .app .tabs{display:flex;align-items:center;gap:3px;padding:3px;border:1px solid var(--border);border-radius:10px;background:#0e1725}
    .app .tabs button.tab{display:flex;align-items:center;justify-content:center;gap:7px;white-space:nowrap;background:transparent;border:1px solid transparent;color:var(--muted);padding:4px 13px;font-size:14px}
    .app .tabs:not(.srm-active) .tab.active,.app .tabs.srm-active #srm-picker-tab,#srm-density[aria-pressed=true]{background:#193a40;border-color:#31645f;color:#94f5dd}
    .tabs .tab:before,#srm-density:before{content:"";display:block;width:16px;height:16px;background:currentColor;-webkit-mask:var(--icon) center/contain no-repeat}
    ${icons.map((path,i)=>'.tabs .tab:nth-child('+(i+1)+'){--icon:'+icon(path)+'}').join('')}
    #srm-density{--icon:${icon('M4 5h16M4 10h16M4 15h16M4 20h16')};padding:7px;color:var(--muted)}
    .stats{display:grid;grid-template-columns:repeat(4,1fr);padding:var(--cell) 0;gap:0;background:linear-gradient(105deg,#15293a,#121e30 65%);border-radius:10px}
    .stats span{display:flex;justify-content:center;gap:12px;align-items:center;color:var(--muted)}
    .stats span+span{border-left:1px solid #2d4057}
    .stats b{font:600 20px/1.35 "Segoe UI",sans-serif}
    .stats span:last-child b{color:#93c6ff}
    .app .toolbar,.options{gap:7px}
    .app .toolbar input:not([type=range],[type=checkbox]),.app .toolbar select,.sound-palette input{background:#0e1928;border-color:#30455d}
    .toolbar:not(:has(select)){position:relative}
    .toolbar:not(:has(select)):before{content:"";display:block;position:absolute;width:16px;height:16px;top:calc(var(--btn)/2 - 8px);left:10px;background:var(--muted);pointer-events:none;-webkit-mask:${icon('M16 16l5 5M10.5 3a7.5 7.5 0 1 0 .01 0')} center/contain no-repeat}
    .app .toolbar:not(:has(select)) input:not([type=checkbox]){padding-left:32px;min-width:150px;flex:1 1 185px}
    .app input::placeholder{color:#8fa4bd}
    .options{column-gap:14px;font-size:12px}
    .options label:has(:checked){color:#d0e6f3}
    .options .hint{margin-left:auto}
    .groups{min-height:0;scrollbar-gutter:stable;padding-right:2px}
    .group{margin-bottom:calc(var(--gap) - 2px);border-color:#26384d}
    .group-head{padding:var(--cell) 12px;min-height:var(--btn);background:#142133}
    .group-head:hover{background:#1b2e44}
    .group-head:not(:has(.closed)){background:#192c40;box-shadow:inset 3px 0 var(--accent)}
    .disclosure{font-size:14px;gap:9px;text-align:left;overflow-wrap:anywhere}
    .chevron,.drag-dots{color:#87cfc5}
    .count,.audio-count{font-size:12px;border:0;color:#bcd0e6;background:#24364c;padding:2px 9px;border-radius:6px}
    .rows-table tr{height:calc(32px + 2 * var(--cell))}
    .rows-table td{padding:calc(var(--cell) * .65) 10px;border-color:#203044}
    .rows-table tr:hover,.palette-row:hover{background:#192d42}
    .rows-table tr:has(input:checked),.rows-table tr.playing{background:#16333b;box-shadow:inset 3px 0 #76e3cb}
    .rows-table .note,.label .note{color:#e4ecf8;font-size:13px}
    .rows-table .raw,.label .raw{color:#96abc4;font:11px/1.5 Consolas,monospace}
    .rows-table .col-actions button+button{margin-left:4px}
    .status{font-size:12px;border-radius:6px;white-space:nowrap}
    .player{padding:var(--cell) 12px;flex-wrap:wrap;gap:8px 14px;background:#122434}
    .player button:last-child{margin-left:auto}
    .player audio{min-width:130px}
    .player .playing-name{color:#acf6e7}
    .app .toolbar:has(select) select{min-width:0;flex:1 1 155px;max-width:100%}
    .app .toolbar:has(select) input:not([type=checkbox]){min-width:62px;flex:1 1 80px;max-width:25%}
    .timeline-layout{gap:var(--gap)}
    .sound-palette{flex:0 0 clamp(150px,24%,310px);min-width:0}
    .sound-palette input{min-width:0;width:100%}
    .palette-row{padding:var(--cell) 7px;color:#c8dbf0}
    .timeline-wrap{min-width:0;background:#101b2a}
    .timeline-ruler{background:#192a40}
    .timeline-mark span{font-size:11px;color:#bdcde0}
    .timeline-clip{background:#19433f;color:#bdfff0;border-color:#438e83}
    .timeline-playhead{background:#ff967e}
    .timeline-hint{line-height:1.7}
    .app .footer{align-items:center;min-height:36px;gap:12px;padding:4px 244px 0 0;border-top:1px solid var(--border)}
    .footer span{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .footer span:first-child{flex:none}
    .app ::-webkit-scrollbar{width:7px;height:7px}
    .app ::-webkit-scrollbar-thumb{background:#344b63}
    @media(max-width:860px){
      .stats+.toolbar input:not([type=checkbox]){flex-basis:45%!important}
      .app .toolbar button:not(.tiny){padding-inline:8px}
      .options .hint{display:none}
    }
    @media(max-width:775px){
      .app{--pad:9px;--gap:7px;--cell:5px;--btn:30px;padding-top:7px}
      .app .header{gap:6px}.header h1{font-size:17px;gap:5px}.header h1:before{width:22px;height:22px}
      .app .tabs button.tab{font-size:13px;padding:3px 8px}
      .tabs .tab:before{display:none}
      .stats span{gap:5px}.stats b{font-size:16px}
      .options{column-gap:8px}
      .app .player{gap:5px 8px;padding:6px}
      .player .volume-control input{width:72px}
      .app .rows-table td{padding-inline:4px}
      .rows-table .col-actions{width:92px}.rows-table .col-check{width:22px}.rows-table .col-status{width:64px}
      .rows-table button.tiny{padding:4px 6px}
      .footer span:first-child{display:none}
    }
    @media(max-width:590px){
      .header{flex-wrap:wrap}.app .tabs{order:3;width:100%}.app .tabs button.tab{flex:1;padding-inline:3px}
      .app .toolbar:not(:has(select)) input:not([type=checkbox]){flex-basis:calc(100% - 68px)!important}
      .app .toolbar{gap:4px}.app .toolbar button:not(.tiny){padding-inline:6px}
      .app .toolbar:has(select) select{flex-basis:115px}
      .timeline-layout .sound-palette{flex-basis:34%;padding:3px}
      .palette-row{padding-inline:2px;gap:3px}.timeline-hint{padding:8px}
      .app .footer{padding-right:218px}
    }
    @media(max-height:510px){
      .app:not(:has(.srm-active)){overflow-y:auto}
      .app .groups,.app .timeline-layout{min-height:180px}
      .app .footer{position:sticky;bottom:0;background:var(--bg)}
    }
  `
  document.body.append(style)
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
  const floating=document.createElement('button')
  floating.id='srm-float';floating.type='button';floating.textContent='置顶小窗'
  floating.title='打开独立模型监视窗口，切回游戏时保持置顶'
  floating.setAttribute('aria-pressed','false')
  floating.onclick=()=>command('monitor',Number(floating.getAttribute('aria-pressed')!=='true'))
  function mount(){
    const tabs=app?.querySelector('.tabs')
    if(!tabs||tabs.contains(tab))return
    tabs.append(tab)
    tabs.parentElement.append(floating,density)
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
  const quickActions=$('#viewport').parentElement
  const actions=document.createElement('section')
  for(const b of [...quickActions.children].slice(1,-1))actions.append(b)
  actions.children[3].classList.add('primary')
  $('#inspectTop').append(actions,$('#undo').parentElement)
  for(const [id,name] of Object.entries({tools:'拾取',studio:'清场',propTools:'道具',material:'材质',pictures:'背景',actors:'角色',layouts:'布局',shortcuts:'键位'})){
    const button=document.createElement('button')
    button.textContent=name
    button.onclick=()=>{
      for(const b of $('#jump').children)b.classList.toggle('active',b===button)
      if(id==='tools'){aside.scrollTop=0;$('#tools').scrollTop=0;return}
      const panel=$('#'+id);panel.open=true;panel.scrollIntoView({block:'start'})
    }
    $('#jump').append(button)
  }
  let propTarget=0,choiceKey='',groupIds=''
  $('#bindParent').onclick=()=>command('actorAt:'+$('#actorList').value,propTarget)
  const val=id=>Number($('#'+id).value)
  const rgb=id=>parseInt($('#'+id).value.slice(1),16)
  $('#paint').onclick=()=>command(($('#finishMode').value==='solid'?'tint:S,':'tint:')+ [rgb('tint'),val('alpha'),rgb('emission'),val('power')].join(',')+',',propTarget)
  $('#unpaint').onclick=()=>command('surfaceReset',propTarget)
  $('#clearPaint').onclick=()=>command('surfaceAll')
  for(const id of ['actorArm','actorOff','actorReset','actorAll'])$('#'+id).onclick=()=>command(id,propTarget)
  $('#poseHandle').onchange=()=>command('handles',val('poseHandle'))
  for(const [i,label] of ['X','Y','Z','转向','缩放'].entries())for(const sign of ['-','+']){
    const b=document.createElement('button')
    b.textContent=label+sign
    b.onclick=()=>command('pose:'+(i<3?'0'+i:i===3?'11':'20')+sign,propTarget)
    $(i<3?'#poseMove':'#poseOther').append(b)
  }
  const shortcuts=['下一候选','显隐','全部恢复','导出遮罩','视口','切换描边','撤销','重做','隐藏描边','复制道具']
  const defaultsKeys=[...'JH8KL9ZY0D'].map(c=>256+c.charCodeAt(0)),keyFields=[]
  const packKeys=keys=>keys.map(k=>k.toString(16).padStart(3,'0')).join('')
  function keyName(code){
    if(!code)return '停用'
    const vk=code&255
    const main=vk>=112?'F'+(vk-111):vk>=96?('Num '+(vk<106?vk-96:['*','+','','-','.','/'][vk-106])):String.fromCharCode(vk)
    return [code&256?'Ctrl':'',code&512?'Shift':'',code&1024?'Alt':'',main].filter(Boolean).join('+')
  }
  function conflict(code,i){
    if(!code)return false
    const vk=code&255
    return !Number.isInteger(code)||code<0||code>2047||!(vk>=48&&vk<=57||vk>=65&&vk<=90||vk>=96&&vk<=123&&vk!==108&&vk!==112)||
      [0x155,0x14f,0x473].includes(code)||(code===0x138&&i!==2)||(code===0x139&&i!==5)
  }
  const keyTip='点击输入框后直接按键。Backspace 或 Delete 停用，Esc 取消。保留 F1、Ctrl+U 和 Ctrl+O。'
  for(const [i,name] of shortcuts.entries()){
    const label=document.createElement('label'),field=document.createElement('input')
    field.readOnly=true;field.type='text';field.setAttribute('aria-label',name)
    label.textContent=name;label.append(field);$('#keyGrid').append(label);keyFields.push(field)
    field.onfocus=()=>{field.value='请按键…';$('#keyNote').textContent=keyTip}
    field.onblur=()=>{field.value=keyName(field.binding)}
    field.onkeydown=e=>{
      if(e.key==='Tab')return
      e.preventDefault();e.stopPropagation()
      if(e.repeat||['Control','Alt','Shift','Meta'].includes(e.key))return
      if(e.key==='Escape'){field.blur();return}
      const code=['Backspace','Delete'].includes(e.key)?0:e.keyCode+(e.ctrlKey?256:0)+(e.shiftKey?512:0)+(e.altKey?1024:0)
      if(e.key==='F1'){$('#keyNote').textContent='F1 由 GakuLoader 保留，请换一个键';return}
      if(e.metaKey||conflict(code,i)){$('#keyNote').textContent='该组合保留或不支持，请使用字母、数字、小键盘或 F2–F12';return}
      field.binding=code;field.blur()
      $('#keyNote').textContent='待保存 · '+name+' '+keyName(code)
    }
  }
  function configure(keys,save){
    const used=keys.filter(Boolean)
    if(keys.length!==10||new Set(used).size!==used.length||keys.some(conflict)){
      $('#keyNote').textContent='快捷键重复或不可用，请重新录入';return
    }
    keyFields.forEach((s,i)=>{s.binding=keys[i];s.value=keyName(keys[i])})
    const packed=packKeys(keys)
    if(save||packed!==packKeys(defaultsKeys))command('keys:'+packed,Number(save))
    $('#keyNote').textContent=save?'已提交键位。'+keyTip:keyTip
    if(save)try{localStorage.setItem('GakuSRM.keys',packed)}catch{$('#keyNote').textContent='本次有效，无法写入本地存储'}
    const label=i=>keyName(keys[i])
    $('#duplicate').textContent='复制道具'+(keys[9]?' · '+label(9):'')
    $('#undo').parentElement.querySelector('small').textContent=label(6)+' / '+label(7)
    $('#mute').parentElement.querySelector('small').textContent=label(8)
    $('#paths small').textContent=label(5)+' 切换'
    $('#viewport').parentElement.nextElementSibling.textContent=label(4)+' 切换视口。'+label(3)+' 导出遮罩至 plugins/GakuSRM-Masks。'
  }
  $('#keySave').onclick=()=>configure(keyFields.map(s=>s.binding),true)
  $('#keyReset').onclick=()=>configure(defaultsKeys,true)
  let remembered=defaultsKeys
  try{
    const data=localStorage.getItem('GakuSRM.keys')||''
    if(/^[A-Z0-9-]{10}$/.test(data))remembered=[...data].map(k=>k==='-'?0:256+k.charCodeAt(0))
    else if(/^[0-9a-f]{30}$/.test(data))remembered=data.match(/.../g).map(k=>parseInt(k,16))
  }catch{}
  configure(defaultsKeys,false)
  if(remembered!==defaultsKeys){
    const reserved=remembered.some(k=>(k&255)===112)
    configure(remembered.map(k=>(k&255)===112?0:k),false)
    if(reserved)$('#keyNote').textContent='旧配置中的 F1 已停用，请重新录入并保存。'
  }
  const canvas=$('#preview'),ctx=canvas.getContext('2d',{willReadFrequently:true})
  let photo=null
  function drawPreview(){
    const gradient=$('#pictureType').value==='gradient'
    $('#photoFile').hidden=gradient
    $('#useImage').disabled=(!gradient&&!photo)||!!upload
    const g=ctx.createLinearGradient(0,0,0,720)
    g.addColorStop(0,$('#fromColor').value);g.addColorStop(1,$('#toColor').value)
    ctx.fillStyle=g;ctx.fillRect(0,0,1280,720)
    ctx.save();ctx.translate(640+12.8*val('panX'),360+7.2*val('panY'));ctx.rotate(val('angle')*Math.PI/180)
    const scale=val('zoom')/100
    if(gradient){
      const grad=ctx.createLinearGradient(0,-360*scale,0,360*scale)
      grad.addColorStop(0,$('#fromColor').value);grad.addColorStop(1,$('#toColor').value)
      ctx.fillStyle=grad;ctx.fillRect(-3000,-3000,6000,6000)
    }else if(photo){
      const ratio=scale*Math.max(1280/photo.width,720/photo.height)
      ctx.scale(ratio,ratio);ctx.drawImage(photo,-photo.width/2,-photo.height/2)
    }else{
      ctx.fillStyle='#fff';ctx.textAlign='center';ctx.font='bold 44px sans-serif';ctx.fillText('选择 PNG 或 JPG 图片',0,375)
    }
    ctx.restore()
  }
  let upload=null,ack=0,timer=0
  for(const id of ['fromColor','toColor','pictureType'])$('#'+id).oninput=drawPreview
  for(const id of ['zoom','panX','panY','angle','power','alpha']){
    const slider=$('#'+id)
    slider.oninput=()=>{
      slider.nextElementSibling.textContent=id==='power'?(val(id)/100).toFixed(1)+'×':val(id)+(id==='angle'?'°':'%')
      if(id!=='power'&&id!=='alpha')drawPreview()
    }
    slider.oninput()
  }
  $('#fitImage').onclick=()=>{for(const id of ['zoom','panX','panY','angle']){const s=$('#'+id);s.value=s.defaultValue;s.oninput()}}
  $('#photoFile').onchange=async e=>{
    const file=e.target.files[0];if(!file)return
    try{
      if(!['image/png','image/jpeg'].includes(file.type)||file.size>24*1024*1024)throw Error()
      const next=await createImageBitmap(file)
      photo?.close();photo=next;drawPreview();$('#photoNote').textContent=file.name+' · '+next.width+' × '+next.height
    }catch{$('#photoNote').textContent='请使用可读取的 PNG 或 JPG 图片，最大 24 MB'}
  }
  function finishUpload(note){
    clearTimeout(timer);upload=null;ack=0;$('#photoNote').textContent=note;drawPreview()
  }
  const hex=Array.from({length:256},(_,i)=>i.toString(16).padStart(2,'0'))
  function sendChunk(){
    clearTimeout(timer)
    const u=upload
    if(u.offset===1280*720){command('picture',u.token);finishUpload('已发送至游戏，请查看操作状态');return}
    const offset=u.offset,end=Math.min(1280*720,offset+8192)
    let data=''
    for(;u.offset<end;u.offset++){
      const p=((719-Math.floor(u.offset/1280))*1280+u.offset%1280)*4
      data+=hex[u.raw[p]]+hex[u.raw[p+1]]+hex[u.raw[p+2]]
    }
    $('#photoNote').textContent='传输中 · '+Math.round(100*end/(1280*720))+'%'
    ack=send('picker.image',{token:u.token,offset,data})
    timer=setTimeout(()=>finishUpload('传输超时，请重试'),6000)
  }
  $('#useImage').onclick=()=>{
    if(upload)return
    upload={raw:ctx.getImageData(0,0,1280,720).data,offset:0,token:Math.floor(Math.random()*100000000)+1}
    $('#useImage').disabled=true;sendChunk()
  }
  $('#clearImage').onclick=()=>{finishUpload('已取消上传并请求恢复场景');command('resetBackdrop')}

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
      const value=groupIds?0:local?.[k]?.[i]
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
    let start=0,x=0,id=0,k=0,drag=false,last=0,group='',token=0
    function sendAxis(n,final){
      if(!Number.isFinite(n))return
      if(group){
        if(group!==groupIds)return
        if(!token){
          token=1+Math.floor(Math.random()*100000000)
          send('picker.command',{action:'multi:'+k+i+':'+group,target:token})
        }
        send('picker.command',{action:'delta:'+n.toFixed(6),target:token})
        return
      }
      if(!id||id!==propTarget)return
      const action='prop'+k+i+'='+n.toFixed(6)
      if(final)command(action,id)
      else send('picker.command',{action,target:id})
    }
    function finish(commit){
      if(!input.busy)return
      const n=input.value.trim()
      if(commit&&n&&Number.isFinite(Number(n)))sendAxis(Number(n),true)
      else if(drag)sendAxis(start,true)
      if(token){command('multiEnd',token);token=0}
      else if(drag&&!group)send('picker.command',{action:'propEnd',target:id})
      input.busy=false;input.readOnly=true;drag=false
      if(group||!commit||!n||!Number.isFinite(Number(n)))renderAxes()
    }
    input.onpointerdown=e=>{
      if(e.button!==0||input.busy||!input.readOnly)return
      e.preventDefault();input.focus();input.setPointerCapture(e.pointerId)
      group=groupIds;id=propTarget;k=Number($('#operation').value);x=e.clientX
      start=Number(input.value);input.busy=true;last=0
    }
    input.onpointermove=e=>{
      if(!input.hasPointerCapture(e.pointerId)||!input.busy)return
      const dx=e.clientX-x
      if(!drag&&Math.abs(dx)<3)return
      if(!drag&&!group)send('picker.command',{action:'propBegin',target:id})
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
      if(typeof data!=='string'||data.length>60000||!/^L1;[-0-9a-fCHVTS:.,;]+$/.test(data))return layoutNote('布局为空或不可读')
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
    if(!items.length){
      const note=document.createElement('div');note.className='emptyNote'
      note.textContent=$('#entitySearch').value.trim()?'没有匹配项':name==='selected'?'在游戏中右键点选，Shift 追加选择':'暂无隐藏对象'
      area.append(note)
    }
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
  $('#queueWarning').onclick=()=>$('#queueWarning').hidden=true
  web?.addEventListener('message',e=>{
    let m=e.data
    if(typeof m==='string'){try{m=JSON.parse(m)}catch{return}}
    if(m?.type==='response'&&!m.ok&&m.error?.code==='picker_queue_full'){
      $('#queueWarning').hidden=false
      return
    }
    if(upload&&m?.id===ack&&m.type==='response'){
      if(m.ok)sendChunk();else finishUpload('上传失败，检查 DLL 版本');return
    }
    if(!pending || m?.id!==pending || m.type!=='response')return
    pending=0
    if(m.ok&&m.result?.unchanged&&revision)return
    revision=0
    if(!m.ok || !Array.isArray(m.result?.items)){$('output').textContent='请检查 GakuSRM DLL 版本';return}
    floating.setAttribute('aria-pressed',String(!!m.result.monitor))
    floating.textContent=m.result.monitor?'关闭小窗':'置顶小窗'
    floating.title=m.result.monitor?'关闭独立模型监视窗口':'打开独立模型监视窗口，切回游戏时保持置顶'
    const {mode,items,status,paths,saveToken,keyWarnings=0}=m.result
    const failedKeys=['Ctrl+8','Ctrl+9'].filter((_,i)=>keyWarnings&(1<<i))
    $('#keyWarning').hidden=!failedKeys.length
    $('#keyWarning').textContent=failedKeys.length?'加载器未能注册 '+failedKeys.join('、')+'，请检查冲突或改键。':''
    $('#shortcuts summary').textContent=failedKeys.length?'快捷键管理 · 注册异常':'快捷键管理'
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
    $('#stats').textContent='已选 '+picked.length+'   /   隐藏 '+items.filter(x=>x.hidden).length
    const choices=single&&single.id===m.result.actorSource?m.result.actorChoices||[]:[]
    if(choiceKey!==JSON.stringify(choices)){
      choiceKey=JSON.stringify(choices)
      $('#actorCandidates').hidden=!choices.length
      $('#actorList').replaceChildren(...choices.map(([id,name,count])=>new Option(name+' · '+count+' 件 #'+id,String(id))))
    }
    const armed=!!single&&single.id===m.result.actor
    $('#actorState').textContent=armed?'已绑定 · '+single.name+' #'+single.id:'单选身体或头发，再绑定角色。'
    $('#poseControls').disabled=!armed
    $('#poseHandle').value=String(m.result.handleMode||0)
    $('#actorArm').disabled=!single||single.locked
    $('#actorOff').disabled=!armed
    $('#paint').disabled=!single||single.type!=='MeshRenderer'||single.locked
    $('#unpaint').disabled=!single
    const lastGroup=groupIds
    groupIds=picked.length>1&&picked.length<=128?picked.map(x=>x.id).sort((a,b)=>a-b).join(',')+',':''
    $('#valueMode').textContent=groupIds?'多选 · 拖动或输入相对增量，松手归零':'单选 · 局部绝对值'
    $('#resetOne').hidden=!!groupIds
    const previous=propTarget
    propTarget=single?.id||0
    local=m.result.transform?.id===propTarget?m.result.transform.values:null
    if(previous!==propTarget||lastGroup!==groupIds||(!local&&!groupIds))for(const input of editors)if(input.busy)input.blur()
    renderAxes()
    $('#photoModel').disabled=!single||!single.visible
    $('#adjust').disabled=groupIds?!picked.some(o=>o.type==='MeshRenderer'&&!o.locked&&!o.hidden):!single||single.type!=='MeshRenderer'||single.locked
    $('#propInfo').textContent=single?(single.label||single.name)+' #'+single.id:picked.length?'已选 '+picked.length+' 项 · 可拖动 XYZ 批量调整':'单选一个静态道具部件'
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
    if(prev===key){revision=m.result.revision||0;return}
    prev=key
    listedItems=items
    renderLists()
    revision=m.result.revision||0
  })
  let listedItems=[]
  $('#entitySearch').oninput=renderLists
  function renderLists(){
    const q=$('#entitySearch').value.trim().toLowerCase()
    const items=q?listedItems.filter(o=>[o.name,o.label,'#'+o.id,o.type,o.parent].some(v=>v?.toLowerCase().includes(q))):listedItems
    list('locked','已锁定',items.filter(x=>x.locked))
    list('selected','选中对象',items.filter(x=>x.selected))
    list('candidates','包围盒候选 · 需核对',items.filter(x=>x.candidate&&!x.selected&&!x.hidden).sort((a,b)=>a.rank-b.rank))
    list('hidden','隐藏对象',items.filter(x=>x.hidden))
  }
  setInterval(()=>{if(!aside.hidden||Date.now()-sent>=1000)refresh()},300)
})()
