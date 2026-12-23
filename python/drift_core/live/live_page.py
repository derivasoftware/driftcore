"""The page around the viewer: the shell a browser opens, which follows the session and swaps in each
new version of the viewer without losing the reader's camera, selection, notes or isolation."""

from __future__ import annotations

import html
import json

from drift_core.live import engine

SHELL = r"""<!doctype html><html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>__NAME__ · __TITLE__</title>
<style>
/* theme: live, written from the theme (DS-393): tools/theme.py --write */
:root{--bg:#eeeeee;--panel:#ffffff;--fg:#1d1d1d;--muted:#6a6a6a;--line:#dcdcdc;--soft:#f2f2f2;--accent:#cf4a14;--ok:#168a4d;--err:#d1343f;--warn:#a47a00;--info:#1d5fbf;--sel:#6B3FB8;--on-sel:#fff;--agent:#4a4a4a;
 font-family:"Figtree",system-ui,"Segoe UI",sans-serif;font-size:13px;color-scheme:light}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){--bg:#171717;--panel:#202020;--fg:#e9e9e9;--muted:#929292;--line:#333333;--soft:#2a2a2a;--accent:#ff8552;--ok:#4fd08a;--err:#f0616d;--warn:#f0cd3c;--info:#8fbcff;--sel:#B79CF0;--on-sel:#171717;--agent:#d4d4d4;color-scheme:dark}}
:root[data-theme="dark"]{--bg:#171717;--panel:#202020;--fg:#e9e9e9;--muted:#929292;--line:#333333;--soft:#2a2a2a;--accent:#ff8552;--ok:#4fd08a;--err:#f0616d;--warn:#f0cd3c;--info:#8fbcff;--sel:#B79CF0;--on-sel:#171717;--agent:#d4d4d4;color-scheme:dark}
/* end theme: live */
*{box-sizing:border-box} html,body{height:100%;margin:0;background:var(--bg);color:var(--fg)}
button{font:inherit;border-radius:0}
.mono,.pill,code{font-family:"JetBrains Mono",ui-monospace,Consolas,monospace}
body{display:grid;grid-template-rows:32px 1fr auto;grid-template-columns:1fr;height:100%}
header{display:flex;align-items:center;gap:8px;padding:0 8px 0 10px;background:var(--panel);border-bottom:1px solid var(--line);white-space:nowrap;overflow:hidden}
header b{font-size:13px} .dot{width:7px;height:7px;border-radius:50%;background:var(--muted);display:inline-block;flex:none} .dot.on{background:var(--ok)} .dot.err{background:var(--err)}
.pill{font-size:11px;border:1px solid var(--line);padding:0 6px;color:var(--muted)}
.pill.err{border-color:var(--err);color:var(--err)} .pill.warn{border-color:var(--warn);color:var(--warn)} #sel{display:none!important}
.pill.agent{cursor:pointer;color:var(--agent);border-color:color-mix(in srgb,var(--agent) 45%,transparent)} .pill.agent.new{background:color-mix(in srgb,var(--agent) 14%,transparent)}
.pill.iso{cursor:pointer;border-color:var(--sel);color:var(--sel)}
#ws{overflow:hidden;text-overflow:ellipsis;min-width:0}
#mode{margin-left:auto;flex:none;cursor:pointer;width:26px;height:22px;border:1px solid var(--line);background:var(--panel);color:var(--fg);font-size:13px;line-height:1}
#views{position:relative;min-width:0;min-height:0} #views iframe{position:absolute;inset:0;width:100%;height:100%;border:0;background:var(--bg)}
/* the bottom panel: the tables and the conversation, folded to its tabs or open at the height the reader left it */
#side{display:flex;flex-direction:column;background:var(--panel);border-top:1px solid var(--line);height:var(--bh,260px);min-height:32px;position:relative}
#side.folded{height:32px} #side.away{display:none}
#side .grip{position:absolute;left:0;right:0;top:-3px;height:6px;cursor:ns-resize;z-index:2} #side.folded .grip{display:none}
#side .bar{flex:none;display:flex;align-items:center;height:31px;padding:0 4px;gap:0;border-bottom:1px solid var(--line);overflow-x:auto;scrollbar-width:none}
#side .bar .tab{flex:none;border:0;background:transparent;color:var(--muted);padding:0 8px;height:31px;font-size:12px;cursor:pointer;border-bottom:2px solid transparent;margin-bottom:-1px}
#side .bar .tab i{display:inline-block;width:6px;height:6px;background:var(--c);margin-right:5px;vertical-align:1px}
#side .bar .tab em{font:normal 10.5px "JetBrains Mono",ui-monospace,monospace;margin-left:4px;color:var(--c)}
#side .bar .tab.on{color:var(--fg);font-weight:600;background:var(--soft);border-bottom-color:var(--c)}
#side.folded .bar .tab.on:not([data-ext]){background:transparent;border-bottom-color:transparent;font-weight:400;color:var(--muted)}
#side .bar .sp{flex:1}
.tabs{display:flex;border:1px solid var(--line);border-left:0;flex:none} .tabs button{cursor:pointer;font-size:11.5px;padding:1px 9px;border:0;border-left:1px solid var(--line);background:var(--panel);color:var(--fg)} .tabs button.on{background:var(--fg);color:var(--bg)}
#fold{flex:none;margin-left:6px;width:28px;height:22px;border:1px solid var(--line);background:var(--panel);color:var(--fg);cursor:pointer}
#side.folded .tabs{display:none}
.pane{flex:1;min-height:0;overflow:auto;display:none} .pane.on{display:block} #side.folded .pane{display:none!important}
.pane.conv.on{display:flex;flex-direction:column}
ul{list-style:none;margin:0;padding:0;display:flex;flex-direction:column}
li button{all:unset;cursor:pointer;font-family:"JetBrains Mono",ui-monospace,monospace;font-size:11.5px;word-break:break-all} li button:hover{text-decoration:underline}
.v{font-size:11.5px;color:var(--muted)} .ch{color:var(--accent)} .rm{color:var(--err);text-decoration:line-through}
#findings li,#coverage li{padding:4px 12px;border-bottom:1px solid var(--soft)}
.f{font-size:12px} .f code{font-size:11px;color:var(--err)} .f code.warn{color:var(--warn)} .f code.info{color:var(--info)}
.rules{padding:6px 10px;gap:6px} .rule{border:1px solid var(--line);padding:6px 9px;display:flex;flex-direction:column;gap:4px;cursor:pointer}
.rule:hover{border-color:var(--muted)} .rule.on{border-color:var(--sel);box-shadow:0 0 0 1px var(--sel)} .rule.dim{opacity:.45}
.rule .hd{display:flex;align-items:center;gap:6px;justify-content:space-between} .rule .nm{font-family:"JetBrains Mono",ui-monospace,monospace;font-weight:600;font-size:12px}
.st{font-size:11px;padding:0 7px;white-space:nowrap} .st.ok{color:var(--ok);border:1px solid var(--ok)} .st.bad{color:var(--err);border:1px solid var(--err)}
.st.def,.st.none{color:var(--muted);border:1px solid var(--line)} .st.warn{color:var(--accent);border:1px solid var(--accent)}
.fx{font-family:"JetBrains Mono",ui-monospace,monospace;font-size:11.5px;line-height:1.45;white-space:pre-wrap;margin:0}
.fx .k{color:var(--sel);font-weight:600} .fx .k.never{color:var(--err)} .fx .k.holds,.fx .k.always{color:var(--ok)}
.br{font-family:"JetBrains Mono",ui-monospace,monospace;font-size:11px;color:var(--err);border-left:2px solid var(--err);padding-left:6px}
.rq{font-family:"JetBrains Mono",ui-monospace,monospace;font-size:10.5px;color:var(--muted)}
/* the conversation: one line a message, its tone on the left, the composer at the foot */
#conv{flex:1;overflow:auto}
.nacts{flex:none;display:flex;gap:4px;padding:4px 10px;border-bottom:1px solid var(--line)} .nacts button{border:1px solid var(--line);background:var(--panel);color:var(--muted);font-size:11px;padding:1px 7px;cursor:pointer} .nacts button:hover{color:var(--fg)}
.msg{display:flex;align-items:baseline;gap:10px;padding:5px 10px 5px 12px;border-bottom:1px solid var(--soft);box-shadow:inset 3px 0 0 var(--c,var(--line))}
.msg.seen{opacity:.55} .msg .at{flex:none;width:58px;font:11px "JetBrains Mono",ui-monospace,monospace;color:var(--muted)}
.msg .who{flex:none;width:46px;font:700 10px "JetBrains Mono",ui-monospace,monospace;color:var(--agent)} .msg.you .who{color:var(--sel)}
.msg .on{flex:none;max-width:200px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font:600 12px "JetBrains Mono",ui-monospace,monospace;color:var(--fg);cursor:pointer}
.msg .on:hover{text-decoration:underline}
.msg .tx{flex:1;font-size:12.5px;line-height:1.4} .msg .num{flex:none;font:700 10px/15px "JetBrains Mono",monospace;min-width:15px;text-align:center;background:var(--c);color:var(--bg)}
.msg .stt{flex:none;font:11px "JetBrains Mono",ui-monospace,monospace;color:var(--muted)}
.msg .b{flex:none;cursor:pointer;width:24px;height:20px;border:1px solid var(--line);background:var(--panel);color:var(--muted);font-size:11px;padding:0} .msg .b.on{border-color:var(--ok);color:var(--ok)}
.compose{flex:none;display:flex;align-items:center;gap:8px;padding:6px 10px;border-top:1px solid var(--line)}
.compose .to{flex:none;font-size:12px;color:var(--muted);max-width:40%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap} .compose .to b{font-family:"JetBrains Mono",monospace;color:var(--fg)}
#ctext{flex:1;min-width:0;height:28px;font:inherit;border:1px solid var(--line);padding:0 8px;background:var(--bg);color:var(--fg)}
#csend{cursor:pointer;border:0;background:var(--sel);color:var(--on-sel);padding:5px 14px;font-size:12px} #csend:disabled{opacity:.4;cursor:default}
.flash{animation:fl 1.2s ease-out} @keyframes fl{from{background:color-mix(in srgb,var(--accent) 18%,var(--panel))}to{background:var(--panel)}}
.add{color:var(--ok)} .chg{color:var(--accent)}
@media (max-width:900px){#counts,#ws{display:none}}
*{scrollbar-width:thin;scrollbar-color:var(--line) transparent}
::-webkit-scrollbar{width:8px;height:8px} ::-webkit-scrollbar-track{background:transparent}
::-webkit-scrollbar-thumb{background:var(--line);border:2px solid transparent;background-clip:padding-box;border-radius:6px} ::-webkit-scrollbar-thumb:hover{background-color:var(--muted)}
#side .bar select.psel{display:none}
@media (max-width:700px){#side .bar .tab{display:none} #side .bar select.psel{display:block;flex:1;min-width:0;margin-right:6px;background:var(--soft);color:var(--fg);border:1px solid var(--line);font:inherit;font-size:12px;padding:3px 6px}}
#side .grip:hover{background:var(--accent);opacity:.5}
.at{cursor:pointer} .at:hover{text-decoration:underline}
/* the source, read only (DS-1162): beside the diagram, the way to and from where a thing is written */
#src{position:absolute;left:0;top:0;bottom:0;width:var(--sw,46%);display:none;flex-direction:column;background:var(--bg);border-right:1px solid var(--line);z-index:1}
#views.split #src{display:flex} #views.split iframe{left:var(--sw,46%);width:calc(100% - var(--sw,46%))}
#src .sh{flex:none;display:flex;align-items:center;gap:6px;height:30px;padding:0 6px 0 8px;background:var(--panel);border-bottom:1px solid var(--line)}
#src select{flex:1;min-width:0;height:22px;font:12px "JetBrains Mono",ui-monospace,monospace;border:1px solid var(--line);border-radius:0;background:var(--bg);color:var(--fg)}
#src .sh button{flex:none;width:26px;height:22px;border:1px solid var(--line);background:var(--panel);color:var(--fg);cursor:pointer}
#src .who{flex:none;max-width:40%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;font:600 12px "JetBrains Mono",monospace;color:var(--sel)}
#code{flex:1;overflow:auto;font:12px/18px "JetBrains Mono",ui-monospace,monospace;white-space:pre;tab-size:2;padding:4px 0}
#code .l{display:flex;cursor:pointer} #code .l:hover{background:var(--soft)}
#code .n{flex:none;width:52px;padding-right:10px;text-align:right;color:var(--muted);opacity:.6;user-select:none}
#code .c{flex:1;padding-right:12px}
#code .l.cur{background:color-mix(in srgb,var(--sel) 13%,transparent)} #code .l.cur .n{color:var(--sel);opacity:1}
#code .l.hov{background:color-mix(in srgb,var(--fg) 7%,transparent)}
#code .k{color:#c4b5fd} #code .m{color:var(--muted)} #code .s{color:#ffd166} #code .r{color:var(--ok)} #code .t{color:#8fbcff}
#src .grip2{position:absolute;top:0;bottom:0;right:-3px;width:6px;cursor:ew-resize}
@media (max-width:900px){#views.split #src{width:100%} #views.split iframe{left:100%} #views.split.both iframe{left:0;width:100%} #views.split.both #src{display:none}}

</style></head><body>
<header><span class="dot" id="dot"></span><b>__TITLE__</b><span class="pill" id="ver">v0</span><span class="pill" id="counts"></span>
<span class="pill" id="find"></span><span class="pill agent" id="agent" hidden></span>
<span class="pill iso" id="isop" hidden title="click to show everything again"></span><span class="pill sel" id="sel" hidden></span><span class="v" id="ws">__WS__</span><button id="mode" title="light or dark" aria-label="light or dark">◐</button></header>
<div id="views"><div id="src"><div class="sh"><select id="sfile" aria-label="File"></select><span class="who" id="swho"></span><button id="sdia" aria-label="The diagram">◧</button><button id="sclose" aria-label="Close the source">✕</button></div><div id="code"></div><div class="grip2" id="sgrip"></div></div></div>
<section id="side" aria-label="Tables">
<div class="grip" id="grip"></div>
<div class="bar"><select class="psel" id="psel" aria-label="Pane"></select><span id="tabs" style="display:contents"></span>
<span class="sp"></span><div class="tabs"><button data-f="all" class="on">all</button><button data-f="bad">broken</button><button data-f="sel">selection</button></div><button id="fold" aria-label="Open or fold the tables">▴</button></div>
<div class="pane conv" data-of="conversation"><div class="nacts"><button id="nfold">fold all</button><button id="nopen">open all</button><button id="nseen">all seen</button><button id="nhide">hide seen</button></div><div id="conv"></div><div class="compose"><span class="to" id="cto"></span><label for="ctext" style="position:absolute;left:-9999px">Message for the agent</label><input id="ctext" autocomplete="off"><button id="csend">send</button></div></div>
<div class="pane" data-of="rules"><ul class="rules" id="rules"><li class="v">none</li></ul></div>
<div class="pane" data-of="findings"><ul id="findings"></ul></div>
<div class="pane" data-of="coverage"><ul id="coverage"></ul></div>
</section>
<script>
const SEVERITIES=__SEVERITIES__;  // the severity table, as the engine writes it (DS-386): a finding is coloured by its row
const sevOf=name=>SEVERITIES.find(s=>s.name===name)||{}; const tone=name=>{const s=sevOf(name); return s.fails?'':(s.keptApart?'info':'warn');};
const views=document.getElementById('views'); let cur=null, version=0, keepSel=null, pending=null, busy=false, ann={notes:[],highlights:[]};
const $=id=>document.getElementById(id); const esc=s=>String(s).replace(/[&<>"]/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c]));
function view(){return cur&&cur.contentWindow&&cur.contentWindow.DS_VIEW;}
// light or dark (DS-893): the reader's choice, kept where the viewer keeps its own, else the system's; the viewer follows,
// and the page's switch is the one switch: the viewer's own leaves its toolbar here
const THEME_KEY='ds-viewer-theme', SYSTEM=matchMedia('(prefers-color-scheme: dark)');
function themeOf(chosen,systemDark){return chosen==='light'||chosen==='dark'?chosen:(systemDark?'dark':'light');}
function chosen(){try{return localStorage.getItem(THEME_KEY);}catch(e){return null;}}
function theme(){const t=themeOf(chosen(),SYSTEM.matches); document.documentElement.dataset.theme=t;
  const d=cur&&cur.contentDocument; if(d&&d.documentElement.dataset.theme!==t) d.documentElement.dataset.theme=t;}
$('mode').onclick=()=>{const t=document.documentElement.dataset.theme==='dark'?'light':'dark'; try{localStorage.setItem(THEME_KEY,t);}catch(e){} theme();};
SYSTEM.addEventListener('change',theme); addEventListener('storage',e=>{if(e.key===THEME_KEY) theme();});  // a choice made in another tab
function oneSwitch(d){const m=d&&d.getElementById('mode'); if(m) m.remove();}
theme();
async function swap(state){ // a new viewer loads hidden; it takes the reader's camera and selection, then replaces the old one
  if(busy){pending=state; return;} busy=true;
  const html=await (await fetch('/page?v='+state.version)).text();
  const old=view(); const cam=old?old.cam:null; const sel=old?old.selected:keepSel;
  const f=document.createElement('iframe'); f.style.visibility='hidden'; f.srcdoc=html.replace(/^(\s*<!doctype html>\s*)?<html/i,m=>m+' data-theme="'+document.documentElement.dataset.theme+'"'); views.appendChild(f);
  await new Promise(res=>{const on=e=>{if(e.source===f.contentWindow&&e.data&&e.data.ds==='ready'){removeEventListener('message',on); res();}}; addEventListener('message',on); setTimeout(res,4000);});
  oneSwitch(f.contentDocument); const v=f.contentWindow.DS_VIEW;
  if(v){ if(cam) v.setCam(cam); if(sel&&v.has(sel)) v.select(sel); v.highlight(ann.highlights); v.notes(drawnNotes()); }
  if(v){v.perspective_(PERSP); if(ACTIVE) v.lightRule(ACTIVE); if(v.isolate&&ISOLATED.length) v.isolate(ISOLATED); paint();}
  f.style.visibility='visible'; if(cur) cur.remove(); cur=f; busy=false;
  if(pending){const p=pending; pending=null; swap(p);} }
let RULES=[], ACTIVE=null, FILTER='all', SELID=null, PERSP='', FINDS=[], COVS=[];
// a link to the Delta tab (DS-1153): #delta, #delta/global or #delta/global/squares opens the page swapped in so
{const h=location.hash.slice(1).split('/'); if(h[0]==='delta'){PERSP='delta';
  try{sessionStorage.setItem('ds-delta',JSON.stringify({view:h[1]==='global'?'global':'diff',global:h[2]==='squares'?'squares':'design'}));}catch(e){}}}
// a finding goes to the entity it is about (DS-488): clicked, it frames it, through the side's [data-id]; on the
// selection, only the findings about what is selected or what it holds
function about(f,id){const x=f.subject||''; return !!id&&(x===id||x.startsWith(id+'::')||x.startsWith(id+'@'));}
function finds(){const keep=f=>FILTER!=='sel'||about(f,SELID);
  const li=f=>`<li class="f"${f.rule?` data-rule="${esc(f.rule)}"`:f.subject?` data-id="${esc(f.subject)}"`:''}><code class="${tone(f.severity)}">${esc(f.code)}</code> ${esc(f.file)}:${f.line}<br>${esc(f.message)}</li>`;
  const none=FILTER==='sel'?(SELID?'<li class="v">none about it</li>':'<li class="v">select something in the viewer</li>'):'<li class="v">none</li>';
  $('findings').innerHTML=FINDS.filter(keep).slice(0,60).map(li).join('')||none;
  $('coverage').innerHTML=COVS.filter(keep).slice(0,60).map(li).join('')||none;}
function perspective(p,rs){PERSP=p; if(!rs&&ACTIVE){const v=view(); if(v&&v.rule) v.lightRule(v.rule); ACTIVE=null; rules();}}
function paint(){const v=view(); if(!v) return; v.highlight(ann.highlights); v.notes(drawnNotes());}
// ---- the reader's side (DS-102, DS-139, DS-147): folded and seen notes, comments, isolation
const store={get(k,d){try{return JSON.parse(localStorage.getItem('dslive.'+k))??d;}catch(e){return d;}},set(k,v){try{localStorage.setItem('dslive.'+k,JSON.stringify(v));}catch(e){}}};
let FOLD=new Set(store.get('fold',[])), OPEN=new Set(store.get('open',[])), HIDESEEN=store.get('hideseen',false), COMMENTS=[], ISOLATED=[];
const keyOf=n=>n.n?'c'+n.n:n.id+'@'+(n.at||'');
const foldedOf=n=>!OPEN.has(keyOf(n));
function keep(){store.set('fold',[...FOLD]); store.set('open',[...OPEN]); store.set('hideseen',HIDESEEN);}
function drawnNotes(){return ann.notes.map((n,i)=>({id:n.id,text:n.text,tone:n.tone,seen:!!n.seen,folded:foldedOf(n),num:i+1})).filter(n=>!(HIDESEEN&&n.seen));}
function fold(ids,act){ann.notes.concat(COMMENTS).filter(n=>ids.includes(n.id)).forEach(n=>{const k=keyOf(n); if(act==='fold'){FOLD.add(k); OPEN.delete(k);} else {FOLD.delete(k); OPEN.add(k);}}); keep(); paint(); notesList();}
function seen(ids,on){fetch('/seen',{method:'POST',body:JSON.stringify({ids,seen:on})});}
function notesList(){conv();} function thread(){conv();}
// one conversation: the agent's notes and the reader's comments, in time, numbered as the map numbers them
// the notes all at once: fold or open them, mark them seen, hide the seen
$('nfold').onclick=()=>{fold(ann.notes.map(n=>n.id),'fold');}; $('nopen').onclick=()=>{fold(ann.notes.map(n=>n.id),'open');};
$('nseen').onclick=()=>seen(ann.notes.filter(n=>!n.seen).map(n=>n.id),true); $('nhide').onclick=()=>{HIDESEEN=!HIDESEEN; keep(); paint(); conv();};
function conv(){$('nhide').textContent=HIDESEEN?'show seen':'hide seen';setTimeout(()=>{if(SIDE.classList.contains('away')) sendTabs();},0);const on=x=>!!SELID&&(x===SELID||String(x).startsWith(SELID+'::')||String(x).startsWith(SELID+'@'));
  const TC={ok:'var(--ok)',warn:'var(--warn)',bad:'var(--err)',info:'var(--info)',accent:'var(--info)',req:'var(--ok)','set-1':'#8fbcff','set-2':'#ffd166','set-3':'#6fd6c4','set-4':'#ff8552','set-5':'#f9a8d4','set-6':'#c9a8ff'};
  const items=ann.notes.map((n,i)=>({at:n.at||'',who:'agent',text:n.text,id:n.id,seen:n.seen,num:i+1,c:TC[n.tone]||'var(--info)'}))
    .concat(COMMENTS.map(c=>({at:c.at,who:'you',text:c.text,id:c.id,read:c.read,c:'var(--sel)'}))).sort((a,b)=>a.at<b.at?-1:a.at>b.at?1:0);
  const shown=items.filter(i=>FILTER!=='sel'||on(i.id));
  const unseen=ann.notes.filter(n=>!n.seen).length;
  count('conversation',items.length?(unseen?`✦ ${unseen}`:String(items.length)):'');
  const ag=$('agent'); ag.hidden=!ann.notes.length; ag.textContent=unseen?`✦ ${unseen} new`:`✦ ${ann.notes.length}`; ag.classList.toggle('new',!!unseen);
  $('conv').innerHTML=shown.map(i=>`<div class="msg${i.who==='you'?' you':''}${i.seen?' seen':''}" style="--c:${i.c}"><span class="at">${esc(i.at)}</span><span class="who">${i.who==='you'?'YOU':'✦ AGENT'}</span>`+
    `<span class="on" data-id="${esc(i.id)}">${esc(short(i.id))}</span>${i.num?`<span class="num">${i.num}</span>`:''}<span class="tx">${esc(i.text)}</span>`+
    `<span class="stt">${i.who==='you'?(i.read?'read':'not read yet'):(i.seen?'':'new')}</span>${i.who==='agent'?`<button class="b${i.seen?' on':''}" data-seen="${esc(i.id)}" aria-label="Seen">✓</button>`:''}</div>`).join('')||
    `<div class="v" style="padding:12px">${FILTER==='sel'&&!SELID?'select something in the viewer':'none'}</div>`;
  $('cto').innerHTML=SELID?`to <b>${esc(short(SELID))}</b>`:'select something to write about it'; $('ctext').disabled=!SELID; $('csend').disabled=!SELID;}
async function send(){const t=$('ctext').value.trim(); if(!t||!SELID) return; $('ctext').value=''; await fetch('/comment',{method:'POST',body:JSON.stringify({id:SELID,text:t})});}
$('csend').onclick=send; $('ctext').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault(); send();}});
addEventListener('keydown',e=>{if((e.ctrlKey||e.metaKey)&&(e.key==='k'||e.key==='K')){e.preventDefault(); const f=[...document.querySelectorAll('#views iframe')].find(x=>x.style.visibility!=='hidden'); if(f){f.focus(); f.contentWindow.postMessage({ds:'palette'},'*');}}});
$('conv').addEventListener('click',e=>{const s=e.target.closest('[data-seen]'); if(s){const n=ann.notes.find(x=>x.id===s.dataset.seen); if(n) seen([n.id],!n.seen); e.stopPropagation();}},true);
// the bottom panel: which tab, folded or open, and its height, kept for the reader
// the panels are those the viewer tells, as the tool declares them in its scene (REQ-01826-1), and the conversation, last
// when none of them places it; the viewer draws the lists it owns, the page the rest: rules, findings, coverage, conversation
const CONV={name:'conv',title:'conversation',color:'agent',css:'',of:'conversation',kinds:[],note:'',folded:'',own:false,n:0};
let PANELS=[CONV], TOLD=false; const N_={};  // until the viewer tells its panels the reader's last one is kept, not replaced
const SIDE=$('side'); let PANE=store.get('pane',null);
const panelOf=p=>PANELS.find(x=>x.name===p), first=()=>(PANELS.find(p=>!p.own)||CONV).name, owned=p=>!!(panelOf(p)||{}).own;
const tint=p=>p.color[0]==='#'?p.color:`var(--${p.color}${p.css?','+p.css:''})`;
function count(of,n){N_[of]=n; PANELS.filter(p=>p.of===of).forEach(p=>{const e=SIDE.querySelector(`.tab[data-pane="${CSS.escape(p.name)}"] em`); if(e) e.textContent=n;});}
const sized=p=>p.own?(p.of==='diagrams'&&!p.n?'':p.n):p.of==='rules'?RULES.filter(r=>inPanel(p,r)&&!away(p,r)).length||'':N_[p.of]||'';
const inPanel=(p,r)=>!p.kinds.length||p.kinds.includes(r.kind), away=(p,r)=>!!p.folded&&r.file.startsWith(p.folded);
const toldBy=b=>{const all=b.bindings.concat(b.witness), text=all.filter(p=>!p[0]); return text.length?text:all;};  // the tool's own text, a pair with no name, else what is bound
function drawTabs(){$('tabs').innerHTML=PANELS.map(p=>`<button class="tab${p.name===PANE?' on':''}" data-pane="${esc(p.name)}"${p.own?' data-ext="1"':''} style="--c:${esc(tint(p))}"><i></i>${esc(p.title)}<em>${esc(sized(p))}</em></button>`).join(''); fillPsel();}
function pane(p,open){if(!panelOf(p)||owned(p)) p=first(); const q=panelOf(p); PANE=p; setTimeout(fillPsel,0); if(TOLD) store.set('pane',p); SIDE.querySelectorAll('.tab').forEach(t=>t.classList.toggle('on',t.dataset.pane===p)); SIDE.querySelectorAll('.pane').forEach(t=>t.classList.toggle('on',t.dataset.of===q.of)); if(q.of==='rules') rules(); if(open) setFold(false);}
function setFold(f){SIDE.classList.toggle('folded',f); $('fold').textContent=f?'▴':'▾'; store.set('folded',f);}
// the viewer's own lists: their tab asks the viewer, which draws them above this bar
function ext(w){const f=cur&&cur.contentWindow; if(f) f.postMessage({ds:'panel-open',open:w},'*');}
SIDE.querySelector('.bar').addEventListener('click',e=>{const t=e.target.closest('.tab'); if(!t) return;
  if(t.dataset.ext){if(PANE===t.dataset.pane){ext(null);} else {ext(t.dataset.pane); setFold(true); markTab(t.dataset.pane);} return;}
  ext(null); if(t.dataset.pane===PANE&&!SIDE.classList.contains('folded')) setFold(true); else pane(t.dataset.pane,true);});
function markTab(p){PANE=p; SIDE.querySelectorAll('.tab').forEach(t=>t.classList.toggle('on',t.dataset.pane===p)); fillPsel();}
function fillPsel(){const s=$('psel'); if(!s) return; s.innerHTML=[...SIDE.querySelectorAll('.bar .tab')].map(t=>`<option value="${t.dataset.pane}"${t.dataset.pane===PANE?' selected':''}>${t.childNodes[1].textContent}${(t.querySelector('em')||{}).textContent?' · '+t.querySelector('em').textContent:''}</option>`).join('');}
$('psel').addEventListener('change',e=>{const t=SIDE.querySelector(`.bar .tab[data-pane="${e.target.value}"]`); if(t) t.click();});
addEventListener('message',e=>{if(!e.data||e.data.ds!=='panel'||!cur||e.source!==cur.contentWindow) return;
  if(e.data.panels){const ps=e.data.panels, was=PANELS.map(p=>p.name).join(); TOLD=true; PANELS=ps.some(p=>p.of==='conversation')?ps:[...ps,CONV]; drawTabs(); if(was!==PANELS.map(p=>p.name).join()&&!e.data.open) pane(store.get('pane',first()));}
  if(e.data.open){markTab(e.data.open); SIDE.classList.add('away'); sendTabs();}
  else if(owned(PANE)){SIDE.classList.remove('away'); pane(store.get('pane',first())); setFold(true);}});
// the viewer draws the same tabs on top of its lists: it is told them, with their counts and colours
function sendTabs(){const f=cur&&cur.contentWindow; if(!f) return; const tabs=[...SIDE.querySelectorAll('.bar .tab')].map(t=>({pane:t.dataset.pane,label:t.childNodes[1].textContent,n:(t.querySelector('em')||{}).textContent||'',c:getComputedStyle(t).getPropertyValue('--c').trim()||'#888'}));
  const cs=getComputedStyle(document.documentElement); tabs.forEach(t=>{const m=t.c.match(/^var\((--[\w-]+)\)$/); if(m) t.c=cs.getPropertyValue(m[1]).trim();}); f.postMessage({ds:'tabs',tabs,filter:{all:'all',bad:'broken',sel:'selection'}[FILTER]},'*');}
addEventListener('message',e=>{if(!e.data||e.data.ds!=='pane'||!cur||e.source!==cur.contentWindow) return; SIDE.classList.remove('away'); pane(e.data.p,true);});
$('fold').onclick=()=>setFold(!SIDE.classList.contains('folded')); $('agent').onclick=()=>pane(PANELS.find(p=>p.of==='conversation').name,true);
{const h=store.get('bh',null); if(h) SIDE.style.setProperty('--bh',h+'px');}
$('grip').addEventListener('pointerdown',e=>{const y0=e.clientY, h0=SIDE.offsetHeight; $('grip').setPointerCapture(e.pointerId);
  const mv=ev=>{const h=Math.max(120,Math.min(innerHeight-120,h0+(y0-ev.clientY))); SIDE.style.setProperty('--bh',h+'px');};
  const up=()=>{$('grip').removeEventListener('pointermove',mv); $('grip').removeEventListener('pointerup',up); store.set('bh',SIDE.offsetHeight);};
  $('grip').addEventListener('pointermove',mv); $('grip').addEventListener('pointerup',up);});
function isoPill(){$('isop').hidden=!ISOLATED.length; $('isop').textContent=`isolated: ${ISOLATED.map(short).join(', ')} ×`;}
$('isop').onclick=()=>{ISOLATED=[]; const v=view(); if(v&&v.isolate) v.isolate([]); fetch('/isolate',{method:'POST',body:JSON.stringify({ids:[],tell:false})}); isoPill();};
drawTabs(); pane(PANE); setFold(store.get('folded',innerWidth<900));
// a rule pressed on a box of the map: its card open in the rules tab, whatever the filter, and in sight (DS-1375)
function openRule(id){ACTIVE=id; if(FILTER!=='all'){FILTER='all'; document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('on',x.dataset.f===FILTER)); finds(); conv(); sendTabs();}
  SIDE.classList.remove('away'); const r=RULES.find(x=>x.id===id), p=PANELS.find(p=>p.of==='rules'&&(!r||inPanel(p,r))); if(!p) return; pane(p.name,true); const on=$('rules').querySelector('.rule.on'); if(on) on.scrollIntoView({block:'nearest'});}
addEventListener('message',e=>{if(e.data&&e.data.ds==='rule'&&cur&&e.source===cur.contentWindow) openRule(e.data.id);});
function activate(id){const v=view(); ACTIVE=v&&v.lightRule?v.lightRule(id):null; rules();}
const short=s=>String(s).replace(/^.*?::sequence::/,'call ').split(/[@:]+/).slice(-2).join('::');
function applies(r,id){if(!id) return false; const under=x=>x===id||String(x).startsWith(id+'::')||String(x).startsWith(id+'@'); return under(r.scope)||(r.applies||[]).some(under)||r.broken.some(b=>b.bindings.some(p=>under(p[1])));}
// a diagnostic speaks of the data, a rule of the design: where a tool gives both, each says which it is, the rules first,
// and a diagnostic says what it found, never that it holds (DS-1379)
function rules(){const dg=r=>r.kind==='diagnostic', q=(panelOf(PANE)||{}).of==='rules'?panelOf(PANE):PANELS.find(p=>p.of==='rules')||{kinds:[],folded:'',note:''}, ALL=RULES.filter(r=>inPanel(q,r)), both=ALL.some(dg)&&!ALL.every(dg), list=[...ALL.filter(r=>!dg(r)),...ALL.filter(dg)].filter(r=>FILTER==='all'||(FILTER==='bad'&&(r.broken.length||r.problems.length))||(FILTER==='sel'&&applies(r,SELID)));
  const li=r=>{const n=r.broken.length;
    const st=r.state&&!n?`<span class="st none">${esc(r.state)}</span>`:r.kind==='definition'?'<span class="st def">definition</span>':r.problems.length?`<span class="st warn">${esc(r.problems[0].code)}</span>`:dg(r)?`<span class="st ${n?'bad':'none'}">${n?'✗ '+n+' found':r.decided===false?'not run':'none found'}</span>`:n?`<span class="st bad">✗ broken ${n}</span>`:r.decided===false?'<span class="st warn">not decided</span>':'<span class="st ok">✓ holds</span>';
    const fx=r.lines.map(l=>`<span class="k ${l[0]}">${esc(l[0])}</span> ${esc(l[1])}`).join('\n');
    const br=r.broken.slice(0,6).map(b=>`<div class="br">${esc(toldBy(b).map(p=>p[0]?p[0]+' = '+short(p[1]):p[1]).join(', '))} · <span class="at" data-src="" data-file="${esc(b.file)}" data-line="${b.line}">${esc(b.file.split('/').pop())}:${b.line}</span></div>`).join('');
    const pr=r.problems.map(p=>`<div class="br">${esc(p.code)} ${esc(p.message)}</div>`).join('');
    return `<li class="rule${ACTIVE===r.id?' on':''}${ACTIVE&&ACTIVE!==r.id?' dim':''}" data-rule="${esc(r.id)}"><div class="hd"><span class="nm">${esc(r.name)}</span>${both&&r.kind!=='definition'?`<span class="st none">${esc(r.kind)}</span>`:''}${st}</div>`+
      (r.title?`<div class="v">${esc(r.title)}</div>`:'')+`<pre class="fx">${fx}</pre>`+br+pr+
      `<div class="rq">${esc(short(r.scope||''))}${r.requirements.length?' · '+esc(r.requirements.join(', ')):''}${r.file?` · <span class="at" data-src="${esc(r.id)}">${esc(r.file.split('/').pop())}:${r.line}</span>`:''}</div></li>`;}, kept=list.filter(r=>!away(q,r)), apart=list.filter(r=>away(q,r));
  $('rules').innerHTML=(q.note?`<li class="v">${esc(q.note)}</li>`:'')+kept.map(li).join('')+(apart.length?`<li><details${apart.some(r=>r.id===ACTIVE)?' open':''}><summary class="v">${apart.length} ${esc(q.more)}</summary><ul class="rules">${apart.map(li).join('')}</ul></details></li>`:'')||
    `<li class="v">${FILTER==='sel'?(SELID?'no rule speaks of it':'select something in the viewer'):'none'}</li>`;}
document.querySelector('.tabs').onclick=e=>{const b=e.target.closest('[data-f]'); if(!b) return; FILTER=b.dataset.f;
  document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('on',x===b)); rules(); finds(); conv(); sendTabs();};
addEventListener('message',e=>{if(!e.data||e.data.ds!=='filter'||!cur||e.source!==cur.contentWindow) return; FILTER={all:'all',broken:'bad',selection:'sel'}[e.data.f]||'all';
  document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('on',x.dataset.f===FILTER)); rules(); finds(); conv();});
function applyAnn(d){ann={notes:d.notes||[],highlights:d.highlights||[]}; COMMENTS=d.comments||COMMENTS; paint(); notesList(); thread();}
function side(s){
  $('ver').textContent='v'+s.version; const c=s.counts||{}; $('counts').textContent=`${c.entities||0} entities · ${c.relations||0} relations`;
  const fs=s.findings||[], n=fs.length, failing=fs.filter(f=>sevOf(f.severity).fails).length;
  const rest=SEVERITIES.filter(x=>!x.fails).map(x=>[x.name,fs.filter(f=>f.severity===x.name).length]).filter(([,k])=>k).map(([nm,k])=>`${k} ${nm}${k===1?'':'s'}`).join(', ');
  $('find').textContent=n?`${failing} failing`+(rest?` · ${rest}`:''):'no findings'; $('find').className='pill'+(failing?' err':(n?' warn':'')); count('findings',n?String(n):'');
  const cov=s.coverage||[]; count('coverage',cov.length?String(cov.length):'');
  FINDS=s.findings||[]; COVS=cov; finds();
  ISOLATED=s.isolated||ISOLATED; isoPill();
  RULES=s.rules||[]; if(ACTIVE&&!RULES.find(r=>r.id===ACTIVE)) ACTIVE=null; rules(); drawTabs();
  }
$('side').addEventListener('click',e=>{const a=e.target.closest('.at'); if(a){a.dataset.src?sourceOf(a.dataset.src):openFile(a.dataset.file,+a.dataset.line,0); return;}  // where it is written, in its file
  const r=e.target.closest('[data-rule]'); if(r) (r.classList.contains('f')?openRule:activate)(r.dataset.rule);});
$('side').onclick=e=>{const b=e.target.closest('[data-id]'); const v=view(); if(b&&v){const k=v.show(b.dataset.id); if(k!=='node') v.frameAny([b.dataset.id]);}};
addEventListener('message',e=>{if(e.data&&e.data.ds==='perspective'&&cur&&e.source===cur.contentWindow) perspective(e.data.p,e.data.rules);});
// the viewer's fullscreen button: the whole page, so the side panel stays (DS-141)
addEventListener('message',e=>{if(e.data&&e.data.ds==='fullscreen'&&cur&&e.source===cur.contentWindow){
  if(document.fullscreenElement) document.exitFullscreen(); else if(document.documentElement.requestFullscreen) document.documentElement.requestFullscreen().catch(()=>{});}});
addEventListener('message',e=>{if(!e.data||!cur||e.source!==cur.contentWindow) return;
  if(e.data.ds==='note'){if(e.data.act==='seen'){const n=ann.notes.find(x=>x.id===e.data.ids[0]); if(n) seen([n.id],!n.seen);} else fold(e.data.ids,e.data.act);}
  if(e.data.ds==='isolate'){ISOLATED=e.data.ids||[]; isoPill(); fetch('/isolate',{method:'POST',body:JSON.stringify({ids:ISOLATED,tell:false})});}});
addEventListener('message',e=>{if(e.data&&e.data.ds==='select'&&cur&&e.source===cur.contentWindow){keepSel=e.data.id; SELID=e.data.id; if(FILTER==='sel'){rules(); finds();} conv();
  $('sel').hidden=!e.data.id; $('sel').textContent=e.data.id?'◉ '+e.data.id:'';
  fetch('/selection',{method:'POST',body:JSON.stringify({id:e.data.id,label:e.data.label})});}});
function connect(){const es=new EventSource('/events'); es.onopen=()=>$('dot').className='dot on';
  es.addEventListener('model',e=>{const s=JSON.parse(e.data); if(window.BOOT&&s.boot!==window.BOOT){location.reload(); return;} window.BOOT=s.boot; side(s); applyAnn(s); if(s.version!==version){version=s.version; swap(s);}});
  es.addEventListener('focus',e=>{const d=JSON.parse(e.data); const v=view(); if(v){const k=v.show(d.id); if(k!=='node') v.frameAny([d.id].concat(d.also||[]));}});
  es.addEventListener('annotate',e=>{const d=JSON.parse(e.data); applyAnn(d); const v=view(); if(v&&d.frame&&d.frame.length) v.frameAny(d.frame);});
  es.addEventListener('isolate',e=>{const d=JSON.parse(e.data); ISOLATED=d.ids||[]; isoPill(); const v=view(); if(v&&v.isolate) v.isolate(ISOLATED);});
  es.addEventListener('error',e=>{if(e.data){$('dot').className='dot err'; $('findings').innerHTML=`<li class="f"><code>error</code> ${esc(JSON.parse(e.data).message)}</li>`;}});
  es.onerror=()=>{$('dot').className='dot'; };}

// ---- the source, read only (DS-1162): where a thing is written, and from a line to what it writes
const SRC={file:null,ents:[],lines:[],cur:null};
const SAID=__SAID__, IDS=SAID.ids?`\\b(${SAID.ids})\\b`:'($^)', KWS=SAID.words.length?`\\b(${SAID.words.join('|')})\\b`:'($^)';  // the tool's own words
function hl(line){let h=esc(line); const c=h.indexOf('//'); let tail=''; if(c>=0){tail=`<span class="m">${h.slice(c)}</span>`; h=h.slice(0,c);}
  const RX=new RegExp('(&quot;.*?&quot;)|'+IDS+'|'+KWS+'|(:\\s*)([A-Z]\\w*)','g');
  h=h.replace(RX,(m,str,id,kw,colon,ty)=>str?`<span class="s">${str}</span>`:id?`<span class="r">${id}</span>`:kw?`<span class="k">${kw}</span>`:`${colon}<span class="t">${ty}</span>`);
  return h+tail;}
async function openFile(f,line,end){if(SRC.file!==f){const d=await (await fetch('/source?file='+encodeURIComponent(f))).json(); if(d.error) return;
    SRC.file=f; SRC.ents=d.entities.map(([id,kind,name,a,b])=>({id,kind,name,a,b})); SRC.lines=d.text.split('\n');
    $('code').innerHTML=SRC.lines.map((l,i)=>`<div class="l" data-l="${i+1}"><span class="n">${i+1}</span><span class="c">${hl(l)||' '}</span></div>`).join('');
    $('sfile').value=f;}
  views.classList.add('split'); views.classList.remove('both'); mark(line,end); if(line){const el=$('code').children[line-1]; if(el) el.scrollIntoView({block:'center'});}}
function mark(a,b){$('code').querySelectorAll('.cur').forEach(x=>x.classList.remove('cur')); if(!a) return; for(let i=a;i<=(b||a);i++){const el=$('code').children[i-1]; if(el) el.classList.add('cur');}}
const at=l=>SRC.ents.filter(e=>e.a<=l&&l<=e.b).sort((x,y)=>(x.b-x.a)-(y.b-y.a))[0];
async function sourceOf(id){if(!id) return; const p=await (await fetch('/place?id='+encodeURIComponent(id))).json(); if(p.error) return; $('swho').textContent=short(id); const was=views.classList.contains('split'); await openFile(p.file,p.line,p.end); if(!was) setTimeout(()=>{const v=view(); if(v&&v.frameAny) v.frameAny([id]);},120);}
fetch('/source/files').then(r=>r.json()).then(d=>{$('sfile').innerHTML=d.files.map(f=>`<option>${esc(f)}</option>`).join('');});
$('sfile').onchange=()=>openFile($('sfile').value,1,0);
$('sclose').onclick=()=>{views.classList.remove('split','both'); store.set('src',false);};
$('sdia').onclick=()=>views.classList.toggle('both');
$('code').addEventListener('click',e=>{const l=e.target.closest('.l'); if(!l) return; const en=at(+l.dataset.l); if(!en) return; mark(en.a,en.b); $('swho').textContent=en.name;
  SRC.from=en.id; const v=view(); if(v){views.classList.add('both'); (v.reveal||v.show).call(v,en.id);}});
let hovL=0; $('code').addEventListener('pointermove',e=>{const l=e.target.closest('.l'); const n=l?+l.dataset.l:0; if(n===hovL) return; hovL=n;
  $('code').querySelectorAll('.hov').forEach(x=>x.classList.remove('hov')); const en=n&&at(n); const v=view(); if(v&&v.hover) v.hover(en?[en.id]:[]);
  if(en) for(let i=en.a;i<=en.b;i++){const el=$('code').children[i-1]; if(el&&!el.classList.contains('cur')) el.classList.add('hov');}});
$('code').addEventListener('pointerleave',()=>{hovL=0; $('code').querySelectorAll('.hov').forEach(x=>x.classList.remove('hov')); const v=view(); if(v&&v.hover) v.hover([]);});
$('sgrip').addEventListener('pointerdown',e=>{const g=$('sgrip'); g.setPointerCapture(e.pointerId); const mv=ev=>{const r=views.getBoundingClientRect(); views.style.setProperty('--sw',Math.max(20,Math.min(80,(ev.clientX-r.left)/r.width*100))+'%');};
  const up=()=>{g.removeEventListener('pointermove',mv); g.removeEventListener('pointerup',up);}; g.addEventListener('pointermove',mv); g.addEventListener('pointerup',up);});
addEventListener('message',e=>{if(!e.data||!cur||e.source!==cur.contentWindow) return;
  if(e.data.ds==='source') sourceOf(e.data.id);
  if(e.data.ds==='select'&&views.classList.contains('split')&&e.data.id){const fromCode=SRC.from&&(SRC.from===e.data.id||SRC.from.startsWith(e.data.id+'::')); SRC.from=null; if(!fromCode) sourceOf(e.data.id);}});
// a row of the bottom panel under the pointer: lit on the map and on the minimap
SIDE.addEventListener('pointerover',e=>{const m=e.target.closest('.msg'); const r=m?m.querySelector('.on'):e.target.closest('[data-id],[data-rule]'); const v=view(); if(!v||!v.hover) return;
  if(!r){v.hover([]); return;} if(r.dataset.id) v.hover([r.dataset.id]); else {const ru=RULES.find(x=>x.id===r.dataset.rule); v.hover(ru?[ru.scope].concat(ru.broken.flatMap(b=>b.bindings.map(p=>p[1]))):[]);}});
SIDE.addEventListener('pointerleave',()=>{const v=view(); if(v&&v.hover) v.hover([]);});
connect();
</script></body></html>"""


def shell(title: str, workspace: str) -> str:
    """The shell for one session, named by its title and its workspace, with the severity table it colours by and what the
    tool says of itself: its name and the words its source is coloured by."""
    table = json.dumps(engine.tool.severities()).replace("</", "<\\/")
    said = engine.session()
    words = json.dumps({"words": said["words"], "ids": said["ids"]}).replace("</", "<\\/")
    return SHELL.replace("__SAID__", words).replace("__NAME__", html.escape(said["name"])).replace("__TITLE__", html.escape(title)).replace("__WS__", html.escape(workspace)).replace("__SEVERITIES__", table)
