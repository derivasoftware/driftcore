// The Delta tab (DS-1153): a design's line, what each merge request changed, as a perspective of its own beside
// structure, behaviour and logic. A tool puts this file into a page only when it asks for it (FormatOptions::line),
// last, after the delta's mode it draws through; the page reads the line from the live session that serves it
// (GET /delta/index, then /delta/step/<k> for each step looked at), never from files beside it.
// The chart across the top is the navigation: one bar per version, stacked by kind of change, a version that does not
// read as a gap; click a bar or ← →; the replay walks it by itself. The step chosen is seen as its own diff (before |
// after of the boxes it touched, drawn by the tool, its rows marked) or over the whole design: the viewer's scene,
// marked by the delta's mode, or the squares of the global map at that step. The panel names the step and every
// element it changed, a change with its fields before -> after.
(()=>{
// ---- the line, decided (DS-1153): what the tab draws from the index and a step's record, with no page ----
const DT_KINDS=['added','changed','renamed','revised','merged','moved','removed'];
const DT_COL={added:'add',changed:'chg',renamed:'ren',revised:'rev',merged:'spl',moved:'mov',removed:'rem'};
const dtTotal=c=>DT_KINDS.reduce((n,k)=>n+((c||{})[k]||0),0);
// a version by its merge request when it names one, and by its revision
const dtNamed=e=>e.session?e.title:(e.mr?'!'+e.mr+' ':'')+String(e.revision).slice(0,9);
// how a version that read was read, when the tool read it without a construct its language has retired (DS-1154): the
// tool says what ("without extern (DS-18)"); "" for a version read as written or one that does not read
const dtRead=e=>e&&e.step>=0&&e.read?'read '+e.read:'';
// the chart's bars in a W x H box: one per version, as wide as fits (2 to 28), stacked by kind of change in the kinds'
// order from the bottom, the tallest the version that changed most, heights by the log of the count; a version that
// changed nothing is flat, one that does not read a gap
function dtBars(entries,W,H){
  const bw=Math.max(2,Math.min(28,(W-20)/Math.max(1,entries.length)));
  const max=Math.log1p(Math.max(1,...entries.map(e=>dtTotal(e.counts))));
  return {bw, bars:entries.map((e,i)=>{const t=dtTotal(e.counts), h=t?(H-22)*Math.log1p(t)/max:0; let y=H-6; const rects=[];
    for(const k of DT_KINDS){const v=(e.counts||{})[k]||0; if(!v) continue; const hh=h*v/t; y-=hh; rects.push({kind:k,y,h:hh});}
    return {x:10+i*bw, gap:e.step<0, flat:e.step>=0&&!t, rects};})};
}
// an enum's values a side lights by their text, by the enum's key on that side: after, the ones it gained; before,
// the ones it lost, under the key it had then
function dtValues(items,sideName){const out={};
  for(const it of items||[]) for(const v of Object.values(it.fields||{})) if(v&&!Array.isArray(v)){
    const key=sideName==='before'&&it.was&&it.was.length?it.was[0]:it.key; out[key]=sideName==='before'?v.minus:v.plus;}
  return out;}
// ---- the line, decided: end ----
const DT_SIGN={added:'+',changed:'~',renamed:'↷',revised:'r',merged:'⑃',moved:'→',removed:'−'};
const DT_ROW={a:'add',c:'chg',n:'ren',v:'rev',x:'spl',m:'mov',r:'rem'};
const DT_KEY='ds-delta';  // what the reader chose, kept for the page the session swaps in on the next save
let IDX=null, CUR=-1, VIEW='diff', GLOBAL='design', OPEN=false, TIMER=null, SPEED=1500, BW=4, FRAMED=false, WAIT=null;
const FILTER=new Set(DT_KINDS), CACHE=new Map();
const $d=id=>document.getElementById(id);
const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
const short=k=>k?String(k).split('@').pop():'';
const total=dtTotal;
const glyph=k=>`<span class="g ${k}" title="${k}">${DT_SIGN[k]||'·'}</span>`;
const named=dtNamed;
const kept=()=>{try{return JSON.parse(sessionStorage.getItem(DT_KEY))||{};}catch(e){return {};}};
const keep=()=>{try{sessionStorage.setItem(DT_KEY,JSON.stringify({view:VIEW,global:GLOBAL,at:IDX&&CUR>=0?IDX.entries[CUR].revision:''}));}catch(e){}};

const dtStyle=document.createElement('style');
dtStyle.textContent=`
:root{--d-add:#168a4d;--d-rem:#c8323d;--d-chg:#b06a00;--d-mov:#1d5fbf;--d-ren:#7c3aed;--d-rev:#0f766e;--d-spl:#be185d;--d-pro:#6a6a6a}
:root[data-theme="dark"]{--d-add:#4fd08a;--d-rem:#f0616d;--d-chg:#f0b54a;--d-mov:#8fbcff;--d-ren:#c9a8ff;--d-rev:#6fd6c4;--d-spl:#f9a8d4;--d-pro:#929292}
#dtab{position:absolute;left:0;right:0;bottom:0;z-index:4;display:grid;grid-template-rows:auto 132px minmax(0,1fr);pointer-events:none;font:12px/1.45 var(--sans,system-ui,sans-serif);color:var(--fg)}
#dtab[hidden],#dtab [hidden]{display:none!important}
#dtab .dt-bar,#dtab .dt-chart,#dtab .dt-side,#dtab .dt-view{pointer-events:auto}
#dtab .dt-bar{display:flex;align-items:center;gap:8px;padding:6px 12px;background:var(--panel);border-top:1px solid var(--line);border-bottom:1px solid var(--line);flex-wrap:nowrap}
#dtab .dt-bar>*{flex:none}
#dtab .dt-sum{flex:1 1 0;min-width:0;display:flex;align-items:center;gap:8px;overflow:hidden;white-space:nowrap}
#dtab .dt-sum .dt-pill{min-width:0;overflow:hidden;text-overflow:ellipsis}
#dtab .dt-pill{font:12px var(--mono,monospace);border:1px solid var(--line);border-radius:999px;padding:2px 9px;white-space:nowrap}
#dtab button,#dtab select{font:12px var(--sans,system-ui,sans-serif);color:var(--fg);background:var(--panel);border:1px solid var(--line);border-radius:999px;padding:2px 10px;cursor:pointer}
#dtab .dt-seg{display:inline-flex}#dtab .dt-seg button{border-radius:0;margin-left:-1px}
#dtab .dt-seg button:first-child{border-radius:999px 0 0 999px;margin-left:0}#dtab .dt-seg button:last-child{border-radius:0 999px 999px 0}
#dtab .dt-seg button[aria-pressed="true"],#dtab #dtplay[aria-pressed="true"]{background:var(--fg);color:var(--bg);border-color:var(--fg)}
#dtab .dt-meta{font:11px var(--mono,monospace);color:var(--muted)}
#dtab .dt-chart{position:relative;background:var(--panel);border-bottom:1px solid var(--line)}
#dtab .dt-chart svg{display:block;width:100%;height:100%}#dtab .dt-chart .bar{cursor:pointer}#dtab .dt-chart .bar:hover .hit{fill:var(--line)}
#dtab .dt-chart .gap{fill:none;stroke:var(--muted);stroke-dasharray:2 2}
#dtab .dt-tip{position:absolute;z-index:2;top:8px;max-width:480px;background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:6px 9px;box-shadow:0 6px 20px rgba(0,0,0,.3);font:11.5px/1.45 var(--mono,monospace);pointer-events:none}
#dtab .dt-main{display:grid;grid-template-columns:minmax(0,1fr) 420px;min-height:0}
#dtab .dt-view{display:grid;grid-template-columns:1fr 1fr;min-height:0;min-width:0;background:var(--bg)}
#dtab.global .dt-view{visibility:hidden;pointer-events:none}
#dtab .dt-pane{display:grid;grid-template-rows:auto minmax(0,1fr);min-height:0;border-right:1px solid var(--line)}
#dtab .dt-pane h4{margin:0;padding:6px 12px;font:600 11px var(--sans,sans-serif);letter-spacing:.06em;text-transform:uppercase;color:var(--muted);border-bottom:1px solid var(--line)}
#dtab .dt-pane h4 span{font:11px var(--mono,monospace);text-transform:none;letter-spacing:0;margin-left:6px}
#dtab .dt-cv{overflow:auto;padding:12px}#dtab .dt-cv svg{max-width:none!important;height:auto}
#dtab .dt-empty{color:var(--muted);font:12px var(--mono,monospace);padding:20px}
#dtab .dt-side{background:var(--panel);border-left:1px solid var(--line);overflow:auto;padding:12px;display:flex;flex-direction:column;gap:10px;min-height:0}
#dtab .dt-side h2{margin:0;font:700 14px/1.35 var(--mono,monospace)}
#dtab .g{display:inline-flex;align-items:center;justify-content:center;min-width:16px;height:16px;padding:0 3px;border-radius:8px;font:700 10.5px/1 var(--mono,monospace);color:var(--panel);flex:none}
${DT_KINDS.map(k=>`#dtab .g.${k}{background:var(--d-${DT_COL[k]})}`).join('')}
#dtab .dt-cnt{display:inline-flex;gap:6px;align-items:center;font:12px var(--mono,monospace)}
#dtab .chips{display:flex;gap:4px;flex-wrap:wrap}#dtab .chips button{display:inline-flex;gap:5px;align-items:center;font:11.5px var(--mono,monospace);padding:2px 8px}
#dtab .chips button[aria-pressed="false"]{opacity:.4}
#dtab .cl{list-style:none;margin:0;padding:0;display:flex;flex-direction:column;gap:2px}
#dtab .cl li{display:grid;grid-template-columns:auto 1fr;gap:8px;padding:4px 6px;border-radius:7px;cursor:pointer;font:11.5px/1.45 var(--mono,monospace)}
#dtab .cl li:hover,#dtab .cl li.on{background:var(--line)}
#dtab .cl .k{color:var(--muted);font-size:10.5px}#dtab .cl .o{color:var(--muted);text-decoration:line-through}
#dtab .cl .f{display:block;font-size:10.5px;color:var(--muted);white-space:pre-wrap;word-break:break-word}#dtab .cl .f b{color:var(--fg);font-weight:600}
#dtab .cl .f .was{color:var(--d-rem)}#dtab .cl .f .now{color:var(--d-add)}
#dtab .prop{font:10px var(--mono,monospace);border:1px dashed var(--muted);border-radius:6px;padding:0 4px;color:var(--muted);margin-left:4px}
#dtab svg .dd-box>rect:first-of-type{stroke-width:2.5px!important}
${Object.entries(DT_ROW).map(([c,v])=>`#dtab svg .dd-${c}>rect:first-of-type{stroke:var(--d-${v})!important}`).join('')}
#dtab svg .dd-r>rect:first-of-type{stroke-dasharray:6 4}#dtab svg .dd-prop>rect:first-of-type{stroke-dasharray:3 3}
#dtab svg .dd-flash>rect:first-of-type{stroke:var(--accent)!important;stroke-width:4px!important}
body.dt-open #card,body.dt-open .mini,body.dt-open #dlhead{display:none!important}
body.dt-open #gmap{top:var(--dt-top,0);right:var(--dt-right,0);bottom:auto;height:var(--dt-height,100%)}
body.dt-open #gmap .bar{display:none}`;
document.head.appendChild(dtStyle);

const tab=document.createElement('div'); tab.id='dtab'; tab.hidden=true;
tab.innerHTML=`<div class="dt-bar"><button id="dtprev" title="the version before (←)">←</button><button id="dtnext" title="the version after (→)">→</button>
<span class="dt-seg" id="dtview"><button data-v="diff" aria-pressed="true" title="before | after of the boxes it touched">diff</button><button data-v="global" aria-pressed="false" title="its changes over the whole design">global</button></span>
<span class="dt-seg" id="dtglob" hidden><button data-g="design" aria-pressed="true" title="the viewer's drawing of the design">design</button><button data-g="squares" aria-pressed="false" title="every box the design ever held, as squares">squares</button></span>
<span class="dt-sum"><span class="dt-pill" id="dtcur">…</span><span class="dt-cnt" id="dtcnt"></span></span><button id="dtplay" aria-pressed="false" title="walk the line version by version (space)">▶ replay</button>
<select id="dtspeed" title="replay speed"><option value="3000">slow</option><option value="1500" selected>normal</option><option value="600">fast</option></select>
<span class="dt-meta" id="dtsrc"></span></div>
<div class="dt-chart"><svg id="dtsv"></svg><div class="dt-tip" id="dttip" hidden></div></div>
<div class="dt-main"><div class="dt-view"><div class="dt-pane"><h4>before<span id="dtbm"></span></h4><div class="dt-cv" id="dtb"></div></div>
<div class="dt-pane"><h4>after<span id="dtam"></span></h4><div class="dt-cv" id="dta"></div></div></div><aside class="dt-side" id="dtside"></aside></div>`;
document.getElementById('stage').appendChild(tab);
$d('dtprev').onclick=()=>select(CUR-1); $d('dtnext').onclick=()=>select(CUR+1);
$d('dtview').onclick=e=>{const b=e.target.closest('[data-v]'); if(b) view(b.dataset.v,GLOBAL);};
$d('dtglob').onclick=e=>{const b=e.target.closest('[data-g]'); if(b) view(VIEW,b.dataset.g);};
$d('dtplay').onclick=()=>play(!TIMER);
$d('dtspeed').onchange=e=>{SPEED=+e.target.value; if(TIMER){play(false); play(true);}};
addEventListener('keydown',e=>{if(!OPEN||e.target.closest('input,textarea,select')) return;
  if(e.key==='ArrowLeft'){select(CUR-1); e.preventDefault();} if(e.key==='ArrowRight'){select(CUR+1); e.preventDefault();}
  if(e.key===' '){play(!TIMER); e.preventDefault();}});
new ResizeObserver(()=>{if(OPEN&&IDX){place(); chart(); FRAMED=false; if(CUR>=0) show();}}).observe(tab);

// the tab's button in the perspectives' bar; the scene opens and closes it as it does the others
const dtBtn=document.createElement('button'); dtBtn.dataset.p='delta'; dtBtn.textContent='delta'; dtBtn.setAttribute('aria-pressed','false');
dtBtn.title='what changed, version by version: the line as a chart, each step as its own diff or over the whole design';
document.querySelector('.tools .persp').appendChild(dtBtn);
// delta is a perspective as the scene's are, the scene drawn meanwhile as the first perspective draws it: the scene's switch is
// wrapped, as the scene wraps its own select, so its bar, DS_VIEW.perspective_ and the live shell, which keeps the
// perspective across the pages it swaps in, all reach the tab
const dtSetPersp=setPersp; let DT_ON=false;
setPersp=function(p){
  if(p!=='delta'){if(DT_ON){DT_ON=false; open(false);} dtSetPersp(p); return;}
  if(DT_ON) return;
  dtSetPersp(''); DT_ON=true;
  document.querySelectorAll('.persp button').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.p==='delta')));
  try{parent!==window&&parent.postMessage({ds:'perspective',p:'delta'},'*');}catch(e){}
  open(true);};
Object.defineProperty(window.DS_VIEW,'perspective',{get(){return DT_ON?'delta':PERSP;},configurable:true,enumerable:true});

// the room the chart and the panel leave over the scene, in the stage's pixels: where the whole design and the squares go
function room(){const st=$d('stage').getBoundingClientRect(), m=tab.querySelector('.dt-main').getBoundingClientRect(), s=$d('dtside').getBoundingClientRect();
  return {l:0,t:m.top-st.top,r:s.left-st.left,b:m.bottom-st.top,st};}
function place(){const r=room(), b=document.body.style;
  b.setProperty('--dt-top',r.t+'px'); b.setProperty('--dt-right',(r.st.width-r.r)+'px'); b.setProperty('--dt-height',(r.b-r.t)+'px');
  const t=document.querySelector('.tools'); tab.style.top=((t?t.getBoundingClientRect().bottom-r.st.top:44)+6)+'px';}
// the whole design fitted into that room, flown to once per entry, so a replay keeps the camera still
function fitRoom(){const r=room(); if(r.r-r.l<40||r.b-r.t<40) return;
  const s=Math.max(.03,Math.min((r.r-r.l-40)/U/WORLD.w,(r.b-r.t-40)/U/WORLD.h,8));
  fly({s,x:WORLD.x+WORLD.w/2-((r.l+r.r)/2/U-W/2)/s,y:WORLD.y+WORLD.h/2-((r.t+r.b)/2/U-H/2)/s});}

async function open(on){
  OPEN=on; document.body.classList.toggle('dt-open',on); tab.hidden=!on;
  if(!on){play(false); FRAMED=false; clearTimeout(WAIT); if(window.DS_DELTA) DS_DELTA.clear(); if(window.dsMap&&dsMap.open) dsMap.open(false); return;}
  place(); if(IDX){chart(); select(CUR); return;}
  const k=kept(); VIEW=k.view==='global'?'global':'diff'; GLOBAL=k.global==='squares'?'squares':'design'; view(VIEW,GLOBAL);
  await index(k.at);
}
// the line's index from the session: made once there, in the background; until it is ready the tab says so and asks again
async function index(at){
  let d=null; try{const r=await fetch('/delta/index'); d=r.ok?await r.json():{offered:false};}catch(e){d={offered:false};}
  if(!OPEN) return;
  if(d.offered===false){$d('dtside').innerHTML='<div class="dt-empty">this page reads no line: the session that serves it gives none</div>'; return;}
  if(d.state==='computing'||d.state==='failed'){$d('dtside').innerHTML=`<div class="dt-empty">${d.state==='failed'?'the line could not be read: '+esc(d.why||''):'reading the line, version by version…'}</div>`;
    if(d.state==='computing') WAIT=setTimeout(()=>index(at),1500); return;}
  IDX=d; const steps=IDX.entries.filter(e=>e.step>=0).length;
  $d('dtsrc').textContent=`${steps} steps${IDX.entries.length>steps?` · ${IDX.entries.length-steps} unread`:''}`;
  if(window.dsMap&&dsMap.load) dsMap.load(IDX.lives);
  const i=IDX.entries.findIndex(e=>e.revision===at); chart(); select(i>=0?i:IDX.entries.length-1);
}

// the line: one bar per version, stacked by kind of change, log height; a version that does not read, a gap
function chart(){
  const sv=$d('dtsv'), es=IDX.entries, W0=sv.clientWidth||1200, H0=sv.clientHeight||132, laid=dtBars(es,W0,H0); BW=laid.bw;
  const ns='http://www.w3.org/2000/svg', mk=(t,a)=>{const e=document.createElementNS(ns,t); for(const [k,v] of Object.entries(a)) e.setAttribute(k,v); return e;};
  sv.textContent=''; sv.setAttribute('viewBox',`0 0 ${W0} ${H0}`);
  es.forEach((e,i)=>{const g=mk('g',{class:'bar'+(e.session?' session':'')}), b=laid.bars[i], x=b.x; g.append(mk('rect',{class:'hit',x,y:0,width:BW,height:H0,fill:'transparent'}));
    if(e.session) g.append(mk('rect',{x:x+.5,y:4,width:Math.max(1,BW-1),height:H0-8,fill:'none',stroke:'var(--muted)','stroke-dasharray':'3 3'}));
    if(b.gap) g.append(mk('rect',{class:'gap',x:x+1,y:12,width:Math.max(1,BW-2),height:H0-20}));
    if(b.flat) g.append(mk('rect',{x:x+.5,y:H0-8,width:Math.max(1,BW-1),height:2,fill:'var(--line)'}));
    for(const r of b.rects) g.append(mk('rect',{x:x+.5,y:r.y,width:Math.max(1,BW-1),height:r.h,fill:`var(--d-${DT_COL[r.kind]})`}));
    g.onclick=()=>{play(false); select(i);}; g.onmousemove=ev=>tip(ev,e); g.onmouseleave=()=>$d('dttip').hidden=true; sv.append(g);});
  sv.append(mk('rect',{id:'dtsel',x:10+Math.max(0,CUR)*BW,y:1,height:H0-2,width:BW,fill:'none',stroke:'var(--accent)','stroke-width':2,rx:2}));
}
function tip(ev,e){const t=$d('dttip'), r=t.parentElement.getBoundingClientRect(); t.hidden=false;
  t.innerHTML=`<b>${esc(named(e))}</b> ${esc(e.date)} · ${esc(e.author)}<br>${esc(e.about||e.title)}<br>`+
    (dtRead(e)?`<i>${esc(dtRead(e))}</i><br>`:'')+
    (e.step<0?`<i>this version does not read: ${esc(e.why)}</i>`:total(e.counts)?DT_KINDS.filter(k=>e.counts[k]).map(k=>`${glyph(k)} ${k} ${e.counts[k]}`).join(' '):'<i>no element changed (layout or prose only)</i>');
  t.style.left=Math.max(4,Math.min(ev.clientX-r.left+12,r.width-490))+'px';}

function step(i){const e=IDX.entries[i]; if(!e||e.step<0) return Promise.resolve(null);
  if(!CACHE.has(e.step)) CACHE.set(e.step,fetch('/delta/step/'+e.step).then(r=>r.ok?r.json():null).catch(()=>null));
  return CACHE.get(e.step);}
async function select(i){
  if(!IDX||!IDX.entries.length) return; i=Math.max(0,Math.min(IDX.entries.length-1,i)); CUR=i; keep(); const e=IDX.entries[i];
  $d('dtsel').setAttribute('x',10+i*BW); $d('dtcur').textContent=$d('dtcur').title=named(e);
  $d('dtcnt').innerHTML=DT_KINDS.filter(k=>(e.counts||{})[k]).map(k=>`${glyph(k)} ${e.counts[k]}`).join(' ');
  step(i+1);  // the next one ahead, for the replay
  const d=await step(i); if(CUR!==i) return;
  side(e,d); show();
}

function view(v,g){VIEW=v; GLOBAL=g; keep();
  $d('dtview').querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.v===v)));
  $d('dtglob').querySelectorAll('button').forEach(b=>b.setAttribute('aria-pressed',String(b.dataset.g===g)));
  $d('dtglob').hidden=v!=='global'; tab.classList.toggle('global',v==='global');
  if(IDX&&CUR>=0) show();}
async function show(){
  const e=IDX.entries[CUR], d=await step(CUR); if(IDX.entries[CUR]!==e) return;
  const squares=VIEW==='global'&&GLOBAL==='squares', design=VIEW==='global'&&GLOBAL==='design';
  place();  // the room as it is laid out now: on the first show the tab has only just been unhidden
  if(window.dsMap&&dsMap.open){dsMap.open(squares); if(squares&&e.step>=0) dsMap.go(e.step+1);}  // the lives count the first version as step 0
  if(window.DS_DELTA){if(design&&d) DS_DELTA.set(d.overlay); else DS_DELTA.clear();}
  if(design&&!FRAMED){fitRoom(); FRAMED=true;} if(!design) FRAMED=false;
  if(VIEW==='diff'){draw('before',e,d); draw('after',e,d);}
}

// the panel: the step, and every element it changed
function side(e,d){
  const s=$d('dtside'), c=e.counts||{};
  let h=`<h2>${e.mr?'!'+e.mr+' ':''}${esc(e.about||e.title)}</h2><div class="dt-meta">${esc(e.date)} · ${esc(String(e.revision).slice(0,9))} · ${esc(e.author)}`+
    (e.step>=0?` · entities ${e.entities[0]} → ${e.entities[1]}`:'')+`</div>`;
  if(e.about&&e.about!==e.title) h+=`<div class="dt-meta">${esc(e.title)}</div>`;
  if(dtRead(e)) h+=`<div class="dt-meta"><i>${esc(dtRead(e))}</i></div>`;
  if(e.step<0){s.innerHTML=h+`<div class="dt-empty">this version does not read: ${esc(e.why)}</div>`; return;}
  if(!d){s.innerHTML=h+'<div class="dt-empty">the session gives no record of this step</div>'; return;}
  h+=`<div class="chips">`+DT_KINDS.filter(k=>c[k]).map(k=>`<button data-k="${k}" aria-pressed="${FILTER.has(k)}">${glyph(k)} ${k} ${c[k]}</button>`).join('')+`</div>`;
  if(!total(c)) h+=`<div class="dt-empty">no element changed: this step moved text or layout only</div>`;
  h+='<ul class="cl">';
  d.items.forEach((it,j)=>{if(!FILTER.has(it.change)) return;
    let body=it.was&&it.was.length?`<span class="o">${esc(short(it.was[0]))}</span> → <b>${esc(short(it.key))}</b>`:`<b>${esc(short(it.key))}</b>`;
    body+=` <span class="k">${esc(it.kind)}</span>`+(it.proposed?'<span class="prop">proposed</span>':'');
    if(it.fields) body+=`<span class="f">`+Object.entries(it.fields).slice(0,4).map(([f,v])=>Array.isArray(v)
      ?`<b>${esc(f)}</b> <span class="was">${esc(v[0]??'∅')}</span> → <span class="now">${esc(v[1]??'∅')}</span>`
      :`<b>${esc(f)}</b> `+v.plus.map(x=>`<span class="now">+${esc(x)}</span>`).concat(v.minus.map(x=>`<span class="was">−${esc(x)}</span>`)).join(' ')+` (${v.of} in all)`).join('\n')+`</span>`;
    h+=`<li data-j="${j}">${glyph(it.change)}<div>${body}</div></li>`;});
  if(d.more) h+=`<li><span></span><span class="k">… ${d.more} more</span></li>`;
  s.innerHTML=h+'</ul>';
  s.querySelector('.chips').onclick=ev=>{const b=ev.target.closest('[data-k]'); if(!b) return; const k=b.dataset.k; FILTER.has(k)?FILTER.delete(k):FILTER.add(k); side(e,d);};
  s.querySelector('.cl').onclick=ev=>{const li=ev.target.closest('[data-j]'); if(!li) return; s.querySelectorAll('.on').forEach(x=>x.classList.remove('on')); li.classList.add('on'); flash(d.items[+li.dataset.j]);};
}

// the diff: the tool's drawing of the boxes touched, each box framed by its change and its rows lit by theirs; an
// enum's values are rows without a name of their own, lit by their text from the values it gained or lost
function draw(sideName,e,d){
  const cv=$d(sideName==='before'?'dtb':'dta'), meta=$d(sideName==='before'?'dtbm':'dtam');
  const dr=d&&d.drawn[sideName];
  if(!dr||!dr.svg){cv.innerHTML=`<div class="dt-empty">${!d?'':dr&&dr.total?'the tool could not draw this side':sideName==='before'?'no box held what changed (all new)':'no box touched on this side'}</div>`; meta.textContent=''; return;}
  cv.innerHTML=dr.svg; const n=Object.keys(dr.marks).length;
  meta.textContent=`${n} box${n===1?'':'es'}${dr.total>n?` of ${dr.total} touched`:''}`;
  const values=dtValues(d.items,sideName);
  const s=cv.querySelector('svg'); if(!s) return;
  const lit=(t,code,frame)=>{let bb; try{bb=t.getBBox();}catch(err){return;}
    const r=document.createElementNS('http://www.w3.org/2000/svg','rect'), fx=+frame.getAttribute('x'), fw=+frame.getAttribute('width');
    r.setAttribute('x',fx+1); r.setAttribute('y',bb.y-2); r.setAttribute('width',fw-2); r.setAttribute('height',bb.height+4);
    r.setAttribute('style',`fill:var(--d-${DT_ROW[code[0]]||'chg'});opacity:.22`+(code.endsWith('?')?';stroke:var(--d-pro);stroke-dasharray:3 3':'')); t.before(r);};
  for(const g of s.querySelectorAll('[data-id]')){const id=g.dataset.id, m=dr.marks[id], vs=values[id]; if(!m&&!vs) continue;
    if(m&&m.box){g.classList.add('dd-box','dd-'+m.box[0]); if(m.box.endsWith('?')) g.classList.add('dd-prop');}
    const frame=g.querySelector('rect'); if(!frame) continue;
    for(const t of g.querySelectorAll('text')){const nm=t.querySelector('.pr-name');
      const code=nm&&m?m.rows[nm.textContent]:(!nm&&vs&&vs.includes(t.textContent.trim())?(sideName==='before'?'r':'a'):'');
      if(code) lit(t,code,frame);}}
}
function flash(it){
  if(VIEW!=='diff') return;
  for(const [sideName,key] of [['before',it.was&&it.was[0]||it.key],['after',it.key]]){
    const cv=$d(sideName==='before'?'dtb':'dta'), s=cv.querySelector('svg'); if(!s) continue;
    let id=key, g=null; while(id&&!(g=s.querySelector(`[data-id="${CSS.escape(id)}"]`))){const k=id.lastIndexOf('::'); id=k>0?id.slice(0,k):null;}
    if(!g) continue; g.classList.remove('dd-flash'); void g.getBBox(); g.classList.add('dd-flash'); setTimeout(()=>g.classList.remove('dd-flash'),1600);
    const bb=g.getBBox(); cv.scrollTo({left:Math.max(0,bb.x-40),top:Math.max(0,bb.y-40),behavior:'smooth'});}
}

// the replay: the chart walked by itself, version by version, in the view chosen
function play(on){
  if(TIMER){clearInterval(TIMER); TIMER=null;}
  if(on&&IDX){if(CUR>=IDX.entries.length-1) select(0);
    TIMER=setInterval(()=>{if(CUR>=IDX.entries.length-1){play(false); return;} select(CUR+1);},SPEED);}
  const b=$d('dtplay'); b.setAttribute('aria-pressed',String(!!TIMER)); b.textContent=TIMER?'⏸ replay':'▶ replay';
}
window.dsDeltaTab={open:()=>setPersp('delta'), select:i=>select(i), view:(v,g)=>view(v,g||GLOBAL), get index(){return IDX;}, get at(){return CUR;}};
})();
