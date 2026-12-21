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
    #releases{width:min(440px,90vw);max-height:86vh;overflow:auto;background:#101f30;color:#e6eff7;border:1px solid #39526a;border-radius:12px;padding:17px;font-size:13px}
    #releases::backdrop{background:#030b16a6}
    #releases section{display:flex;align-items:center;flex-wrap:wrap;gap:8px;margin:10px 0}
    #releaseClose{margin-left:auto}
    #releaseTitle{color:#85edda;font-size:16px}
    #releaseBody{white-space:pre-wrap;overflow-wrap:anywhere;max-height:30vh;overflow:auto;background:#0a1522;padding:10px;border-radius:8px}
    #releaseNote{display:block;color:#bed0e0;margin:12px 0}
    #guide{padding:0;background:#122334;border:1px solid #294354;border-radius:9px;flex:none}
    #guide summary{display:flex;align-items:center;flex-wrap:wrap;list-style:none;gap:6px 16px;padding:8px 11px;font-size:12px}
    #guide summary::-webkit-details-marker{display:none}
    #guide summary span{white-space:nowrap;display:inline-flex;align-items:center;gap:6px}
    #guide summary b{color:var(--mint);font-weight:600}
    #guide summary em{margin-left:auto;font-style:normal;color:#acc6de}
    #guide summary em:after{content:" ▾"}
    #guide[open] summary em:after{content:" ▴"}
    #guide summary:focus-visible{outline:2px solid var(--mint);border-radius:8px}
    #guide kbd{font:600 12px/1.5 "Segoe UI","Microsoft YaHei UI",sans-serif;color:#b3f5e6;background:#1c3942;border:1px solid #365863;border-bottom-width:2px;border-radius:5px;padding:0 6px}
    #guide kbd.warn{color:#ffd6a2;background:#3d3022;border-color:#705135}
    #guideBody{border-top:1px solid #294354;margin:0 11px;max-height:25vh;overflow:auto;padding:6px 0;font-size:12px}
    #guideBody p{margin:3px 0 6px;color:#c6d7e8}
    #guideBody strong{color:var(--mint);margin-right:8px}
    #guideMore{display:flex;gap:6px 16px;flex-wrap:wrap;margin:7px 0}
    #guideMore span{display:inline-flex;align-items:center;gap:5px}
    #lesson{background:#102e36;border-left:3px solid var(--mint);padding:6px 10px;border-radius:6px;font-size:12px}
    #lesson button{padding:3px 7px;margin-left:auto}
    #partsList{max-height:205px;overflow:auto}
    #partsList section{justify-content:space-between;overflow-wrap:anywhere}
    #partsList span{flex:1}
    #guideHint{margin:-5px 2px 2px;color:#afc7da;font-size:12px}
    aside:not(.full) #guide{margin:9px 0}
    @media(max-width:690px){.full #guide{margin-bottom:8px}}
    @media(max-height:480px){aside.full{overflow:auto} .full #columns{flex:none}}
    </style>
    <dialog id="releases" aria-label="版本与更新">
      <section><strong id="releaseCurrent"></strong><button id="releaseClose">关闭</button></section>
      <section><label><input id="checkDaily" type="checkbox"> 每日自动检查</label>
      <label><input id="previewFeed" type="checkbox"> 包含预览版</label></section>
      <small>通过 GitHub 检查公开版本，仅提醒，不自动安装。</small>
      <span id="releaseNote" role="status"></span>
      <div id="releaseOffer" hidden><b id="releaseTitle"></b><p id="releaseBody"></p>
        <section><button id="laterRelease">明天提醒</button><button id="skipRelease">跳过此版本</button></section></div>
      <section><button id="releaseCheck" class="primary">检查更新</button><button id="releaseOpen">查看全部版本</button></section>
    </dialog>
    <div id="quick"><button id="open">实体拾取</button><button id="quickMute" hidden>隐藏描边</button><button id="quickUndo" hidden>撤销</button></div>
    <aside hidden><header><strong>实体拾取</strong><span id="stats">等待场景</span><nav id="jump"></nav><button id="close">收起</button></header>
    <details id="guide">
      <summary><b>游戏内操作</b>
        <span><kbd>Ctrl + 右键</kbd>点选</span>
        <span><kbd>Delete</kbd>隐藏</span>
        <span><kbd id="guideRestore">Ctrl+8</kbd><span id="guideRestoreLabel">全部恢复</span></span>
        <em>操作说明</em>
      </summary>
      <div id="guideBody">
        <p><strong>点选</strong>回到游戏画面，按住 Ctrl 右键点击模型。核对描边和「选中对象」列表。选错时点「下一候选」，包围盒候选可能被遮挡。</p>
        <p><strong>多选</strong>按住 Ctrl + Shift 右键点选可增减对象。开启右键拾取后可直接右键点选、右键拖框，按住 Shift 拖框可追加。</p>
        <p><strong>隐藏</strong>松开鼠标和所有组合键，再单按 Delete。只隐藏模型，随时可以恢复。输入框有焦点时请改用面板的「隐藏」。</p>
        <p><strong>恢复</strong>在「隐藏对象」中点「恢复」可找回单个对象。「全部恢复」会恢复通过拾取隐藏的对象。</p>
        <p><strong>拍摄</strong>点「隐藏描边」可保留选中状态并关闭插件高亮。角色材质自身的轮廓不受此开关控制。</p>
        <div id="guideMore"></div>
        <button id="restart">重新体验入门</button> <button id="guideKeys">管理快捷键</button>
      </div>
    </details>
    <div id="guideHint"></div>
    <section id="lesson" hidden><span id="lessonText"></span><button id="dismiss">跳过</button></section>
    <div id="columns"><div id="tools"><label><input type="checkbox" id="enabled"> 免按 Ctrl 拾取 · 启用右键框选和悬停预览</label>
    <details class="studio" id="studio"><summary>摄影棚 · 清场与纯色背景</summary>
      <section><button id="photoModel">只留此模型</button><button id="photoKeep">只留角色</button><button id="photoHide">隐藏角色</button></section>
      <small>只留角色会隐藏舞台、灯带和特效的渲染器，保留锁定项。点「撤销」可恢复。</small>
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
      <details id="place"><summary>贴地与等距排列</summary>
        <section>地面 Y <input id="floorY" aria-label="地面高度" type="number" value="0" step="0.1" style="width:78px"><button id="ground">贴地</button></section>
        <section>间距 <input id="gap" aria-label="中心间距" type="number" value="1" min="0.001" step="0.1" style="width:78px"><button id="rowX">沿 X 排列</button><button id="rowZ">沿 Z 排列</button></section>
        <small>按世界包围盒底部贴到指定水平面。多选按中心坐标从小到大排列，首件不动。可整批撤销。</small>
      </details>
      <details id="track"><summary>关键帧 · 单轴预览</summary>
        <section><select id="trackAxis" aria-label="关键帧轴"><option value="00">位置 X</option><option value="01">位置 Y</option><option value="02">位置 Z</option><option value="10">旋转 X</option><option value="11">旋转 Y</option><option value="12">旋转 Z</option><option value="20">缩放 X</option><option value="21">缩放 Y</option><option value="22">缩放 Z</option></select>
        <input style="width:78px" type="number" id="trackTime" aria-label="关键帧秒数" value="0" min="0" max="3600" step="0.1">秒
        <button id="trackAdd">记录当前值</button></section>
        <small id="trackFrames"></small>
        <section><button id="trackPlay">预览</button><button id="trackMotion">跟随 GakuMotion</button>
        <button id="trackStop">停止</button><button id="trackClear">清空帧</button></section>
        <small id="trackNote"></small><small>切换选择后清空，未写入布局。播放时请勿手动调整同一道具。</small>
      </details>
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
      <small id="actorState">单选身体、头发或脸部，再绑定角色。仅在可识别独立角色层级时启用。</small>
      <section><label><input id="actorHold" type="checkbox" checked disabled> 保持变换</label>
        <select id="actorMode" aria-label="角色保持方式" disabled><option value="0">绝对锁定</option><option value="1">相对偏移</option></select>
        <small id="actorCount">保持中 0 人</small></section>
      <details id="wardrobe"><summary>角色部件</summary>
        <button id="parts">刷新部件</button><div id="partsList"></div>
        <small>只切换单个 Renderer 的显示状态，合并网格无法拆分。可撤销或全部恢复。</small>
      </details>
      <details id="presets"><summary>角色变换预设</summary>
        <section><select id="actorSlot" aria-label="预设槽位"><option>1</option><option>2</option><option>3</option></select>
        <button id="saveActor">保存预设</button><button id="loadActor">应用预设</button></section>
        <small id="actorNote"></small><small>应用到当前绑定角色，只写入已编辑轴。缩放按倍率，绝对位置按父节点局部坐标。包含描边设置。</small>
      </details>
      <fieldset id="poseControls" disabled>
        <section id="poseMove"></section><section id="poseOther"></section>
        <section><select id="poseHandle" aria-label="角色手柄"><option value="0">手柄关闭</option><option value="1">移动手柄</option><option value="2">旋转手柄</option><option value="3">缩放手柄</option></select><button id="actorReset">还原当前角色</button></section>
      </fieldset>
      <details><summary>角色原生描边 · 实验性</summary>
        <fieldset id="inkControls" disabled>
          <label class="rangeRow">线宽<input id="inkWidth" type="range" min="0" max="100" value="100"><span>100%</span></label>
          <label><input type="checkbox" id="inkAuto"> 放大时自动补偿线宽</label>
          <section><button id="inkApply">应用线宽</button><button id="inkOff">关闭描边</button><button id="inkReset">还原材质</button></section>
        </fieldset>
        <small id="inkState"></small>
        <small>先用「隐藏描边」排除拾取高亮。只调整支持的蒙皮材质。补偿按放大倍率取倒数，退出编辑后保留。</small>
      </details>
      <section><button id="actorAll">还原所有角色</button></section>
      <small>每个角色独立设置。绝对锁定固定已调整的局部轴，相对偏移跟随动画，缩放按倍率叠加。退出编辑后继续保持。重新绑定可还原单人。</small>
    </details>
    <details id="hierarchy" class="studio"><summary>实体层级</summary>
      <section><button id="treeRefresh">刷新层级</button><small>展开节点，点击名称选中整组</small></section>
      <div id="branchList"></div>
    </details>
    <details class="studio" id="layouts"><summary>场景工程与摄影棚布局</summary>
      <details id="project"><summary>场景工程 · 含角色</summary>
        <section><select id="projectSlot" aria-label="工程槽位"><option>1</option><option>2</option><option>3</option></select>
        <button id="saveProject">保存工程</button><button id="loadProject">应用工程</button></section>
        <section><button id="projectExport">导出工程</button><button id="projectImport">导入工程</button><input id="projectFile" type="file" hidden accept=".json"></section>
        <small id="projectNote"></small><small>包含下方布局内容与角色预设，不含图片、动画和灯光。请在相同场景应用，跳过无法识别的路径。导入后需手动应用。</small>
      </details>
      <section><select id="layoutSlot" aria-label="布局槽位"><option value="1">布局 1</option><option value="2">布局 2</option><option value="3">布局 3</option></select>
      <button id="saveLayout">保存布局</button><button id="loadLayout">应用布局</button></section>
      <section><button id="exportLayout">导出 JSON</button><button id="importLayout">导入 JSON</button>
      <input id="layoutFile" type="file" hidden accept=".json,application/json"></section>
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
    <section><button id="mute">隐藏描边</button><small id="muteHint">保留选择</small></section>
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
  function command(action,target=0){
    // Ignore a snapshot requested before a checkbox edit. Fetch authoritative state after the tick.
    if(['actorHold','actorRelative','gpuPick','on','off','handles'].includes(action)){pending=0;revision=0}
    send('picker.command',{action,target});setTimeout(refresh,80)
  }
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
    #srm-release{white-space:nowrap;color:#b3cde1;font-size:13px}
    #srm-release.fresh{color:#091f25;background:#83e5d1;font-weight:600}
    @media(max-width:960px){.app .header{flex-wrap:wrap}}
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
    if(open){aside.scrollTop=0;fit();refresh()}
  }
  const floating=document.createElement('button')
  floating.id='srm-float';floating.type='button';floating.textContent='置顶小窗'
  floating.title='打开独立模型监视窗口，切回游戏时保持置顶'
  floating.setAttribute('aria-pressed','false')
  floating.onclick=()=>command('monitor',Number(floating.getAttribute('aria-pressed')!=='true'))
  const releaseButton=document.createElement('button')
  releaseButton.id='srm-release'
  releaseButton.title='版本与更新'
  const releases=$('#releases'),current='0.4.1',day=86400000
  const pref=(key,d='')=>{try{return localStorage.getItem('GakuSRM.updates.'+key)??d}catch{return d}}
  const remember=(key,value)=>{try{localStorage.setItem('GakuSRM.updates.'+key,value)}catch{}}
  const notice=s=>$('#releaseNote').textContent=s
  const channel=()=>$('#previewFeed').checked?'preview':'stable'
  $('#previewFeed').checked=pref('channel')==='preview'
  $('#checkDaily').checked=pref('daily','1')==='1'
  $('#releaseCurrent').textContent='当前版本 v'+current
  function version(s){
    if(typeof s!=='string')return
    const m=/^v?(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})\.(0|[1-9]\d{0,5})(?:-preview\.(0|[1-9]\d{0,5}))?$/.exec(s)
    return m&&[+m[1],+m[2],+m[3],m[4]===undefined?Infinity:+m[4]]
  }
  function newer(a,b){
    const x=version(a),y=version(b)
    if(!x||!y)return false
    for(let i=0;i<4;i++)if(x[i]!==y[i])return x[i]>y[i]
    return false
  }
  let offer=null,job=null,openId=0
  function renderRelease(force=false){
    const visible=offer&&(force||pref('skip')!==offer.tag&&!(pref('later')===offer.tag&&Number(pref('until'))>Date.now()))
    releaseButton.textContent=visible?'有更新':'版本'
    releaseButton.classList.toggle('fresh',!!visible)
    releaseButton.title=visible?'发现新版本 '+offer.tag:'版本与更新 · v'+current
    $('#releaseOffer').hidden=!visible
    $('#releaseTitle').textContent=visible?'发现新版本 '+offer.tag:''
    $('#releaseBody').textContent=visible?offer.body||'请前往发布页查看更新说明。':''
    $('#releaseOpen').textContent=visible?'前往发布页下载':'查看全部版本'
  }
  function cachedRelease(){
    offer=null
    try{
      const c=JSON.parse(pref('cache.'+channel(),'null'))
      if(c&&newer(c.tag,current)&&typeof c.body==='string'&&(channel()==='preview'||!c.tag.includes('-')))offer=c
    }catch{}
    renderRelease()
    const last=Number(pref('success.'+channel()))
    notice(last?'上次检查成功于 '+new Date(last).toLocaleString():'尚未检查，点击「检查更新」获取版本信息。')
  }
  function finishCheck(error){
    if(!job)return
    const j=job;job=null
    clearTimeout(j.timer)
    $('#releaseCheck').disabled=$('#previewFeed').disabled=false
    if(error){notice(error);return}
    try{
      const data=JSON.parse(new TextDecoder('utf-8',{fatal:true}).decode(j.bytes.subarray(0,j.size)))
      if(j.preview?!Array.isArray(data):!version(data?.tag_name))throw Error()
      let best=null,recognized=false
      for(const item of j.preview?data:[data]){
        const tag=item?.tag_name
        if(!version(tag)||item.draft||(!j.preview&&(item.prerelease||tag.includes('-'))))continue
        recognized=true
        if(newer(tag,best?.tag||current))best={tag,body:typeof item.body==='string'?item.body.slice(0,6000):''}
      }
      if(!recognized)throw Error()
      offer=best
      remember('cache.'+channel(),JSON.stringify(best))
      remember('success.'+channel(),Date.now())
      renderRelease(j.manual)
      notice(best?($('#releaseOffer').hidden?'已按设置暂缓提醒。':'请退出游戏后再运行新包内的 install.cmd。'):'当前渠道没有更高版本。')
    }catch{notice('发布信息格式无法识别，请前往发布页查看。')}
  }
  function checkRelease(manual){
    if(job||!web)return
    const now=Date.now(),key='attempt.'+channel(),elapsed=now-Number(pref(key))
    if(!manual&&(!$('#checkDaily').checked||elapsed>=0&&elapsed<day))return
    remember(key,now)
    const j=job={token:Math.floor(Math.random()*2000000000)+1,preview:channel()==='preview',manual,
      bytes:new Uint8Array(1048576),size:0}
    $('#releaseCheck').disabled=$('#previewFeed').disabled=true
    notice('正在检查 GitHub 发布记录…')
    j.timer=setTimeout(()=>finishCheck('检查超时，请稍后重试。'),24000)
    j.id=send('release.check',{token:j.token,preview:Number(j.preview)})
  }
  function releaseReply(m){
    if(!m||m.type!=='response')return false
    if(openId&&m.id===openId){
      openId=0
      if(!m.ok||!m.result?.accepted)notice('请手动打开 https://github.com/yunjiansky-a11y/GakuSRM/releases')
      return true
    }
    const j=job
    if(!j||m.id!==j.id)return false
    const r=m.result
    if(!m.ok||!r){finishCheck('无法连接更新服务，请确认 DLL 与面板版本一致。');return true}
    const read=()=>{if(j===job)j.id=send('release.read',{token:j.token,offset:j.size})}
    if(r.accepted===false)finishCheck('检查过于频繁，请稍后重试。')
    else if(r.accepted||r.pending)setTimeout(read,250)
    else if(r.code!==200)finishCheck([403,429].includes(r.code)?'GitHub 暂时限制请求，请稍后重试。':'检查失败，请确认网络或直接查看发布页。')
    else if(typeof r.data!=='string'||! /^(?:[a-f0-9]{2})+$/.test(r.data)||j.size+r.data.length/2>j.bytes.length)finishCheck('发布信息不完整。')
    else{
      for(let i=0;i<r.data.length;i+=2)j.bytes[j.size++]=parseInt(r.data.slice(i,i+2),16)
      if(r.more)read();else finishCheck()
    }
    return true
  }
  releaseButton.onclick=()=>releases.showModal()
  $('#releaseClose').onclick=()=>releases.close()
  $('#releaseCheck').onclick=()=>checkRelease(true)
  $('#checkDaily').onchange=e=>remember('daily',Number(e.target.checked))
  $('#previewFeed').onchange=()=>{remember('channel',channel());cachedRelease()}
  $('#releaseOpen').onclick=()=>{openId=send('release.open',{tag:$('#releaseOffer').hidden?'':offer.tag})}
  $('#skipRelease').onclick=()=>{remember('skip',offer.tag);renderRelease();releases.close()}
  $('#laterRelease').onclick=()=>{remember('later',offer.tag);remember('until',Date.now()+day);renderRelease();releases.close()}
  cachedRelease()
  const autoCheck=()=>{if(!document.hidden){renderRelease();checkRelease(false)}}
  setTimeout(autoCheck,5000)
  setInterval(autoCheck,3600000)
  document.addEventListener('visibilitychange',autoCheck)
  function mount(){
    const tabs=app?.querySelector('.tabs')
    if(!tabs||tabs.contains(tab))return
    tabs.append(tab)
    tabs.parentElement.append(releaseButton,floating,density)
    tabs.addEventListener('click',e=>{if(!tab.contains(e.target))show(false)})
    if(!aside.hidden)show(true,true)
  }
  if(app)new MutationObserver(mount).observe(app,{childList:true,subtree:true})
  mount()
  window.addEventListener('resize',fit)
  tab.onclick=()=>show(true,true)
  $('#open').title=tab.title='游戏画面中 Ctrl + 右键点选，松开后按 Delete 隐藏'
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
  for(const [id,name] of Object.entries({tools:'拾取',studio:'清场',propTools:'道具',material:'材质',pictures:'背景',actors:'角色',layouts:'工程',shortcuts:'键位'})){
    const button=document.createElement('button')
    button.textContent=name
    button.onclick=()=>{
      for(const b of $('#jump').children)b.classList.toggle('active',b===button)
      if(id==='tools'){aside.scrollTop=0;$('#tools').scrollTop=0;return}
      const panel=$('#'+id);panel.open=true;if(id==='layouts')$('#project').open=true;panel.scrollIntoView({block:'start'})
    }
    $('#jump').append(button)
  }
  let propTarget=0,choiceKey='',groupIds=''
  let inkSignature=''
  const inkLabel=()=>$('#inkWidth').nextElementSibling.textContent=$('#inkWidth').value+'%'
  $('#inkWidth').oninput=inkLabel
  $('#inkApply').onclick=()=>command('ink:'+(Number($('#inkWidth').value)+($('#inkAuto').checked?101:0)),propTarget)
  $('#inkOff').onclick=()=>command('ink:0',propTarget)
  $('#inkReset').onclick=()=>{inkSignature='';command('inkReset',propTarget)}
  $('#actorMode').onchange=()=>command('actorRelative',Number($('#actorMode').value))
  $('#actorHold').onchange=()=>command('actorHold',Number($('#actorHold').checked))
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
  let guideKeys=defaultsKeys,guideWarnings=0,guideState=''
  function updateGuide(){
    const key=i=>guideKeys[i]?keyName(guideKeys[i]):'已停用'
    const restore=$('#guideRestore')
    const failed=!!(guideWarnings&1)&&guideKeys[2]===0x138
    restore.textContent=failed?'按键冲突':guideKeys[2]?key(2):'已停用'
    $('#guideRestoreLabel').textContent=failed||!guideKeys[2]?'请点「全部恢复」':'全部恢复'
    restore.classList.toggle('warn',failed)
    $('#muteHint').textContent=(guideKeys[8]?key(8)+' · ':'')+'保留选择，仅切换插件高亮'
    const more=$('#guideMore')
    more.replaceChildren()
    for(const i of [0,1,6,7,8,9,4,3,5]){
      if(!guideKeys[i]||(i===5&&guideKeys[i]===0x139&&(guideWarnings&2)))continue
      const row=document.createElement('span'),kbd=document.createElement('kbd')
      kbd.textContent=key(i);row.append(kbd,shortcuts[i]);more.append(row)
    }
    actions.children[0].title='切换同一位置的重叠候选 · '+key(0)
    actions.children[3].title='游戏中单按 Delete 隐藏选中对象'
    actions.children[6].title=failed||!guideKeys[2]?'点击恢复所有拾取隐藏项':'全部恢复 · '+key(2)
  }
  $('#guideKeys').onclick=()=>{
    $('#guide').open=false
    $('#shortcuts').open=true
    $('#shortcuts').scrollIntoView({block:'start'})
  }
  function guideStep(mode,items,warnings){
    if(guideWarnings!==warnings){guideWarnings=warnings;updateGuide()}
    const hidden=items.some(o=>o.hidden)
    const selected=items.some(o=>o.selected&&!o.hidden)
    const state=[mode,hidden,selected].join()
    if(state===guideState)return
    guideState=state
    $('#guideHint').textContent=selected?'确认选中对象后，松开组合键和鼠标，在游戏中单按 Delete。'
      :hidden?'在「隐藏对象」中点「恢复」找回单个模型，或点「全部恢复」。'
      :mode?'已开启右键拾取。直接右键点选或拖框，按住 Shift 可追加。'
      :'回到游戏画面，按住 Ctrl 并右键点击模型。无需开启拾取模式。'
  }
  function configure(keys,save){
    const used=keys.filter(Boolean)
    if(keys.length!==10||new Set(used).size!==used.length||keys.some(conflict)){
      $('#keyNote').textContent='快捷键重复或不可用，请重新录入';return
    }
    keyFields.forEach((s,i)=>{s.binding=keys[i];s.value=keyName(keys[i])})
    guideKeys=keys.slice();updateGuide()
    const packed=packKeys(keys)
    if(save||packed!==packKeys(defaultsKeys))command('keys:'+packed,Number(save))
    $('#keyNote').textContent=save?'已提交键位。'+keyTip:keyTip
    if(save)try{localStorage.setItem('GakuSRM.keys',packed)}catch{$('#keyNote').textContent='本次有效，无法写入本地存储'}
    const label=i=>keyName(keys[i])
    $('#duplicate').textContent='复制道具'+(keys[9]?' · '+label(9):'')
    $('#undo').parentElement.querySelector('small').textContent=label(6)+' / '+label(7)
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
  // A transient track belongs to one renderer generation and one local axis.
  let trackKey='',frames=[],play=null
  const noteTrack=t=>$('#trackNote').textContent=t
  function endTrack(text){
    if(play){
      clearInterval(play.timer)
      if(play.began)send('picker.command',{action:'propEnd',target:play.id})
      play=null
    }
    if(text)noteTrack(text)
  }
  function resetTrack(){
    endTrack('单选静态道具，至少记录两个不同时间点')
    frames=[]
    $('#trackFrames').textContent=''
    $('#trackAxis').disabled=false
  }
  $('#trackClear').onclick=resetTrack
  $('#trackStop').onclick=()=>endTrack('已停止，保留当前位置')
  $('#trackAdd').onclick=()=>{
    endTrack()
    const axis=$('#trackAxis').value,t=$('#trackTime').valueAsNumber,v=local?.[axis[0]]?.[axis[1]]
    if(!trackKey||!Number.isFinite(v))return noteTrack('请单选可编辑的可见道具')
    if(!Number.isFinite(t)||t<0||t>3600)return noteTrack('时间范围为 0 到 3600 秒')
    if(axis[0]==='2'&&frames.some(f=>f.t!==t&&f.v*v<=0))return noteTrack('缩放不能跨过零')
    if(frames.length>=100&&!frames.some(f=>f.t===t))return noteTrack('最多 100 帧')
    frames=frames.filter(f=>f.t!==t).concat({t,v}).sort((a,b)=>a.t-b.t)
    $('#trackAxis').disabled=true
    $('#trackFrames').textContent=frames.map(f=>f.t+'s → '+Number(f.v.toFixed(4))).join(' · ')
    noteTrack('已记录 '+frames.length+' 帧，同一时间再次记录可替换')
  }
  function applyFrame(t){
    const p=play
    if(!p||!Number.isFinite(t))return endTrack('时间无效')
    let b=frames.findIndex(f=>f.t>=t)
    if(b<0)b=frames.length-1
    const from=frames[Math.max(0,b-1)],to=frames[b]
    const ratio=b?Math.min(1,(t-from.t)/(to.t-from.t)):1
    let delta=to.v-from.v
    if(p.axis[0]==='1')delta=((delta%360+540)%360)-180
    const value=(from.v+ratio*delta).toFixed(6)
    if(value===p.last)return
    if(!p.began){
      send('picker.command',{action:'propBegin',target:p.id})
      p.began=true
    }
    send('picker.command',{action:'frame:'+p.generation+':prop'+p.axis+'='+value,target:p.id})
    p.last=value
  }
  function startTrack(sync){
    endTrack()
    if(frames.length<2||!trackKey)return noteTrack('请先记录两个时间点')
    const p=play={id:propTarget,generation:trackKey.split(':')[1],axis:$('#trackAxis').value,start:performance.now()}
    noteTrack(sync?'跟随 GakuMotion 时间，暂停时可拖动进度':'正在预览，停止后可撤销')
    p.timer=setInterval(()=>{
      if(document.hidden||$('aside').hidden||!$('#track').open||!$('#propTools').open)return endTrack('面板关闭，已停止')
      const now=performance.now()
      if(sync){
        if(p.request){
          if(now-p.sent>1500)endTrack('GakuMotion 响应超时')
          return
        }
        p.sent=now
        p.request=send('motion.state')
      }else{
        const t=frames[0].t+(now-p.start)/1000
        applyFrame(t)
        if(t>=frames.at(-1).t)endTrack('预览结束')
      }
    },50)
  }
  $('#trackPlay').onclick=()=>startTrack(false)
  $('#trackMotion').onclick=()=>startTrack(true)
  document.addEventListener('visibilitychange',()=>{if(document.hidden&&play)endTrack('已暂停播放')})
  window.addEventListener('pagehide',()=>endTrack())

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
  let requestedHandles=null
  function updateHandles(){
    const mode=$('#handles').checked?Number($('#operation').value)+1:0
    requestedHandles={mode,until:performance.now()+750}
    command('handles',mode)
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
  let lesson=true,practice=0,stage=0,partsKey='',placeIds=''
  try{lesson=!localStorage.getItem('GakuSRM.lesson1')}catch{}
  function teach(items){
    if(!lesson)return
    const item=items.find(o=>o.id===practice)
    if(stage===1&&item?.hidden)stage=2
    if(stage===2&&item&&!item.hidden)stage=3
    if(stage===2&&!item)stage=0
    if(stage===1&&(!item?.selected||items.filter(o=>o.selected).length!==1))stage=0
    if(stage===0){
      const picks=items.filter(o=>o.selected&&!o.hidden&&!o.locked&&!o.blocked)
      if(picks.length===1&&items.filter(o=>o.selected).length===1){practice=picks[0].id;stage=1}
    }
    $('#guideHint').hidden=true
    $('#lesson').hidden=false
    $('#lessonText').textContent=['1 / 3　切回游戏，Ctrl + 右键点选一件道具。无需开启拾取模式。','2 / 3　松开 Ctrl 和右键，单按 Delete 隐藏选中的道具。','3 / 3　在「隐藏对象」中点「恢复」，找回刚才的道具。','练习完成。展开「操作说明」可查看其他快捷键。'][stage]
    $('#dismiss').textContent=stage===3?'完成':'跳过'
  }
  $('#dismiss').onclick=()=>{lesson=false;$('#lesson').hidden=true;$('#guideHint').hidden=false;try{localStorage.setItem('GakuSRM.lesson1','1')}catch{}}
  $('#restart').onclick=()=>{lesson=true;stage=0;$('#guide').open=false;teach([]);revision=0;refresh()}
  for(const [id,axis] of [['ground',1],['rowX',0],['rowZ',2]])$('#'+id).onclick=()=>{
    const n=$(axis===1?'#floorY':'#gap').valueAsNumber
    if(!Number.isFinite(n)||Math.abs(n)>10000||(axis!==1&&n<=0))return $('output').textContent='请输入有效的高度或正间距'
    command('place:'+axis+':'+n+':'+placeIds)
  }
  $('#parts').onclick=()=>command('parts')
  function showParts(rows,armed){
    const signature=JSON.stringify([armed,rows])
    if(partsKey===signature)return
    partsKey=signature
    $('#parts').disabled=!armed
    const list=$('#partsList')
    list.textContent=armed?(rows.length?'':'暂无可用部件'):'请先绑定角色'
    if(armed)for(const [id,name,hidden,locked] of rows){
      const row=document.createElement('section'),txt=document.createElement('span'),btn=document.createElement('button')
      txt.textContent=name+' #'+id
      btn.textContent=hidden?'恢复':'隐藏';btn.disabled=!!locked
      btn.onclick=()=>command(hidden?'partShow':'partHide',id)
      row.append(txt,btn);list.append(row)
    }
  }
  let layoutRequest=null
  function validPose(t){
    if(typeof t!=='string'||t.length>300||!t.endsWith(','))return false
    const fields=t.slice(0,-1).split(','),a=fields.map(Number)
    if(a.length!==15||fields.some(x=>! /^-?\d+(?:\.\d+)?$/.test(x)||Math.abs(+x)>10000))return false
    return [0,1,2,3,7,11].every(i=>/^-?\d+$/.test(fields[i]))&&[0,1].includes(a[0])&&[0,1].includes(a[1])&&a[2]>=-1&&a[2]<=201&&
      [3,7].every(i=>a[i]>=0&&a[i]<=7)&&(a[11]===0||a[11]===7&&a[12]>0&&a[12]===a[13]&&a[13]===a[14])
  }
  function validProject(t){
    if(typeof t!=='string'||t.length>60000||!t.startsWith('P1;'))return false
    const pair=t.slice(3).split('|')
    if(pair.length!==2||pair[1]&&!validLayout(pair[1]))return false
    if(!pair[0])return !!pair[1]
    if(!pair[0].endsWith(';'))return false
    const rows=pair[0].slice(0,-1).split(';'),seen=new Set()
    return rows.length<=32&&rows.every(row=>{
      const [key,pose,...rest]=row.split(':')
      if(rest.length||seen.has(key)||! /^(?:[a-f0-9]{2})+$/.test(key)||!validPose(pose))return false
      seen.add(key);return true
    })
  }
  const slotKey=k=>'GakuSRM.'+k+'.v1.'+$('#'+k+'Slot').value
  const slotNote=(k,t)=>$('#'+k+'Note').textContent=t
  const valid=(k,t)=>k==='actor'?validPose(t):validProject(t)
  for(const [k,title] of [['actor','Actor'],['project','Project']]){
    const describe=()=>{try{const e=JSON.parse(localStorage.getItem(slotKey(k)));slotNote(k,e?'保存于 '+e.time:'空槽位')}catch{slotNote(k,'无法读取槽位')}}
    $('#'+k+'Slot').onchange=describe;describe()
    $('#save'+title).onclick=()=>{
      if(layoutRequest||saveRequest)return slotNote(k,'正在保存，请稍后重试')
      const key=slotKey(k)
      try{if(localStorage.getItem(key)&&!confirm('覆盖当前槽位？'))return}catch{return slotNote(k,'无法访问本地存储')}
      const req=layoutRequest={id:Math.floor(Math.random()*100000000)+1,key,k}
      slotNote(k,'正在保存…');command('save'+title,req.id)
      setTimeout(()=>{if(layoutRequest===req){layoutRequest=null;slotNote(k,'保存超时，原槽位未改动')}},8000)
    }
    $('#load'+title).onclick=()=>{
      try{
        const t=JSON.parse(localStorage.getItem(slotKey(k)))?.data
        if(!valid(k,t))return slotNote(k,'槽位为空或内容无效')
        if(k==='project'&&!confirm('将工程叠加到当前场景？角色和材质不能整体撤销。'))return
        command((k==='actor'?'preset:':'project:')+t,k==='actor'?propTarget:0)
        slotNote(k,'已请求应用，请查看操作结果')
      }catch{slotNote(k,'无法读取槽位')}
    }
  }
  $('#projectExport').onclick=()=>{
    try{
      const data=JSON.parse(localStorage.getItem(slotKey('project')))?.data
      if(!validProject(data))throw Error()
      const a=document.createElement('a')
      a.href=URL.createObjectURL(new Blob([JSON.stringify({format:'GakuSRM.project',version:1,data})],{type:'application/json'}))
      a.download='GakuSRM-project-'+$('#projectSlot').value+'.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),30000)
      slotNote('project','已请求下载 '+a.download)
    }catch{slotNote('project','请先保存有效工程')}
  }
  $('#projectImport').onclick=()=>$('#projectFile').click()
  $('#projectFile').onchange=async e=>{
    const file=e.target.files[0],key=slotKey('project');e.target.value=''
    if(!file)return
    try{
      if(file.size>100000)throw Error()
      const obj=JSON.parse(await file.text())
      if(obj.format!=='GakuSRM.project'||obj.version!==1||!validProject(obj.data)||key!==slotKey('project')||layoutRequest)throw Error()
      if(localStorage.getItem(key)&&!confirm('覆盖当前工程槽位？'))return
      localStorage.setItem(key,JSON.stringify({data:obj.data,time:new Date().toLocaleString()}))
      slotNote('project','已导入，点击应用工程后生效')
    }catch{slotNote('project','导入失败，原工程未改动')}
  }
  const layoutKey=()=>'GakuSRM.layout.v1.'+$('#layoutSlot').value
  const layoutNote=t=>$('#layoutNote').textContent=t
  // Keep the file boundary as strict as Studio::ParseLayout. Never apply on import.
  function validLayout(data){
    if(typeof data!=='string'||data.length>60000||!data.endsWith(';')||/[^0-9a-fLCHVTS:.,;-]/.test(data))return false
    const [version,color,...rows]=data.slice(0,-1).split(';')
    const uint=(s,max)=>/^\d+$/.test(s)&&Number(s)<=max
    if(version!=='L1'||(color==='-1'?!rows.length:!uint(color,0xffffff)))return false
    const paths=new Set()
    let copies=0
    for(const row of rows){
      const split=row.indexOf(':'), path=row.slice(0,split)
      const key=/^(?:C([1-9]\d{0,19})-)?(?:[a-f0-9]{2})+$/.exec(path)
      if(split<1||!key||paths.has(path)||!row.endsWith(','))return false
      if(key[1]&&(++copies>64||BigInt(key[1])>18446744073709551615n))return false
      paths.add(path)
      const fields=row.slice(split+1,-1).split(','),seen=new Set()
      for(let i=0;i<fields.length;){
        const tag=fields[i++],group=tag==='H'?'V':tag==='T'?'S':tag
        if(seen.has(group))return false
        seen.add(group)
        if(group==='V')continue
        if(group==='S'){
          for(const max of [0xffffff,100,0xffffff,800])if(!uint(fields[i++],max))return false
        }else{
          if(!/^[012]$/.test(tag))return false
          for(let j=0;j<3;j++){
            const s=fields[i++],n=Math.abs(Math.fround(Number(s)))
            if(!/^-?\d+(?:\.\d+)?$/.test(s)||n>100000||(tag==='2'&&(n<.001||n>100)))return false
          }
        }
      }
      if(key[1]&&!['0','1','2'].every(k=>seen.has(k)))return false
    }
    return true
  }
  $('#exportLayout').onclick=()=>{
    try{
      const data=JSON.parse(localStorage.getItem(layoutKey()))?.data
      if(!validLayout(data))return layoutNote('请先保存有效布局')
      const file=JSON.stringify({format:'GakuSRM.layout',version:1,data})
      const a=document.createElement('a')
      a.href=URL.createObjectURL(new Blob([file],{type:'application/json'}))
      a.download='GakuSRM-layout-'+$('#layoutSlot').value+'.json'
      a.click()
      setTimeout(()=>URL.revokeObjectURL(a.href),30000)
      layoutNote('已请求下载 '+a.download)
    }catch{layoutNote('导出失败，请检查布局槽位')}
  }
  $('#importLayout').onclick=()=>$('#layoutFile').click()
  $('#layoutFile').onchange=async e=>{
    const file=e.target.files[0],key=layoutKey()
    e.target.value=''
    if(!file)return
    if(file.size>100000)return layoutNote('文件超过 100 KB，未导入')
    try{
      const obj=JSON.parse(await file.text())
      if(obj?.format!=='GakuSRM.layout'||obj.version!==1||!validLayout(obj.data))throw Error()
      if(layoutRequest||key!==layoutKey())return layoutNote('槽位已切换或正在保存，请重新导入')
      if(localStorage.getItem(key)&&!confirm('覆盖布局 '+key.slice(-1)+' 的存档？'))return layoutNote('已取消，原槽位未改动')
      localStorage.setItem(key,JSON.stringify({data:obj.data,time:new Date().toLocaleString()}))
      layoutNote('已导入布局 '+key.slice(-1)+'，点击应用布局后生效')
    }catch{layoutNote('导入失败，原槽位未改动')}
  }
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
      if(!validLayout(data))return layoutNote('布局为空或不可读')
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
      note.textContent=$('#entitySearch').value.trim()?'没有匹配项':name==='selected'?'在游戏画面中按 Ctrl + 右键点选模型':'暂无隐藏对象'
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
    if(releaseReply(m))return
    if(m?.type==='response'&&!m.ok&&m.error?.code==='picker_queue_full'){
      if(play)endTrack('操作队列已满，播放停止')
      $('#queueWarning').hidden=false
      return
    }
    if(play?.request&&m?.id===play.request&&m.type==='response'){
      play.request=0
      if(!m.ok||!m.result?.available)return endTrack('GakuMotion 未就绪，已停止')
      applyFrame(m.result.time)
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
    guideStep(mode,items,keyWarnings);teach(items)
    const failedKeys=['Ctrl+8','Ctrl+9'].filter((_,i)=>keyWarnings&(1<<i))
    $('#keyWarning').hidden=!failedKeys.length
    $('#keyWarning').textContent=failedKeys.length?'加载器未能注册 '+failedKeys.join('、')+'，请检查冲突或改键。':''
    $('#shortcuts summary').textContent=failedKeys.length?'快捷键管理 · 注册异常':'快捷键管理'
    if(layoutRequest?.k&&layoutRequest.id===saveToken){
      const {k,key}=layoutRequest
      try{
        if(!valid(k,paths))throw Error()
        localStorage.setItem(key,JSON.stringify({data:paths,time:new Date().toLocaleString()}))
        slotNote(k,'槽位 '+key.slice(-1)+' 已保存')
      }catch{slotNote(k,'未保存，原槽位未改动')}
      layoutRequest=null;command('saved')
    }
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
    // A state request sent before a toggle may arrive after the next edit.
    if(requestedHandles&&(requestedHandles.mode===m.result.handleMode||performance.now()>requestedHandles.until))requestedHandles=null
    if(!requestedHandles&&Number.isInteger(m.result.handleMode)){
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
    showParts(m.result.actorParts||[],armed)
    $('#saveActor').disabled=$('#loadActor').disabled=!armed
    placeIds=picked.map(o=>o.id).sort((a,b)=>a-b).join(',')+','
    $('#ground').disabled=!picked.length
    $('#rowX').disabled=$('#rowZ').disabled=picked.length<2
    const boundNode=armed&&choices.length===1?choices[0]:null
    const boundName=boundNode?boundNode[1]+' #'+boundNode[0]+' · '+boundNode[2]+' 件':single?.name+' #'+single?.id
    $('#actorState').textContent=armed?'已绑定 · '+boundName:choices.length?'请核对父节点名称和部件数，确认只包含当前角色，再点击「绑定此节点」。':'单选身体、头发或脸部，再绑定角色。'
    $('#actorHold').disabled=!armed
    $('#actorHold').checked=m.result.actorHold!==false
    $('#actorMode').disabled=!armed
    $('#actorMode').value=m.result.actorRelative?'1':'0'
    $('#actorCount').textContent='保持中 '+(m.result.heldActors||0)+' 人'
    $('#poseControls').disabled=!armed
    $('#inkControls').disabled=!armed
    const [widthPct,autoInk,slots]=m.result.ink||[100,0,0]
    const signature=[armed?single.id:0,widthPct,autoInk,slots].join()
    if(signature!==inkSignature){
      inkSignature=signature
      $('#inkWidth').value=widthPct
      inkLabel()
      $('#inkAuto').checked=!!autoInk
      $('#inkState').textContent=!armed?'请先绑定角色':slots?'已修改 '+slots+' 个材质槽 · '+widthPct+'%'+(autoInk?' · 自动补偿':''):'未应用 · 保留原材质'
    }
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
    const gen=m.result.transform?.generation
    const nextKey=local&&gen&&single?.visible&&!single.hidden&&!single.locked?propTarget+':'+gen:''
    if(trackKey!==nextKey){trackKey=nextKey;resetTrack()}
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
