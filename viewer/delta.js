// What changed, laid over the scene (DS-1081, delta roadmap step 8): a tool puts this file into a page only when it
// gives the page a delta, after every other mode, inside the viewer's own code, and DELTA beside the scene (a
// viewer::DeltaOverlay as JSON, packed). The scene is the later version's; the overlay marks its boxes and rows
// (added, changed, moved, renamed, revised, merged), draws what went as dashed ghosts under the box that held it, and
// says on the card what the change did. Other modes drive it through window.DS_DELTA: set(overlay), clear(),
// history.open(key, events), summary().
const dlInflate=async p=>{try{return JSON.parse(await new Response(new Blob([Uint8Array.from(atob(p),c=>c.charCodeAt(0))]).stream()
  .pipeThrough(new DecompressionStream('deflate'))).text());}catch(e){return null;}};
let DL=null, DLBY=new Map(), DLGONE=new Map(), DLIN=new Map(), DLHIT=[];
const DL_ORDER=['added','changed','renamed','revised','merged','moved','removed'];
const DL_SIGN={added:'+',changed:'~',renamed:'→',revised:'→',merged:'⇉',moved:'↕',removed:'−',findings:'§'};
const DL_WORD={added:'Added',changed:'Changed',renamed:'Renamed',revised:'Revised',merged:'Merged',moved:'Moved',removed:'Removed'};
const dlCol=m=>({added:K.ok,changed:K.warn||K.accent,renamed:K.accent,revised:K.req||K.accent,merged:K.accent,
  moved:K.muted,removed:K.bad,findings:K.muted}[m]||K.accent);
// a node's mark: its own, or for a function's signature row its function's
const dlMarkOf=id=>DLBY.get(id)||(String(id).endsWith('#sig')?DLBY.get(String(id).slice(0,-4)):undefined);
const dlName=m=>N[m.key]?qual(m.key):(m.name||String(m.key).split(/::|@/).pop());
const dlWhere=key=>{const p=N[key]?N[key].parent:(DL&&DL.marks.find(m=>m.key===key)||{}).parent; return p&&N[p]?anc(p).reverse().map(a=>N[a].label).join(' › '):'';};

function dlSet(o){DL=o&&Array.isArray(o.marks)?o:null; DLBY=new Map(); DLGONE=new Map(); DLIN=new Map();
  if(DL) DL.marks.forEach(m=>{
    if(m.mark==='removed'){if(N[m.parent]){const l=DLGONE.get(m.parent)||[]; l.push(m); DLGONE.set(m.parent,l);} return;}
    // one mark per key: the core's overlay holds it (REQ-01483-2); an overlay made elsewhere that marks a key twice
    // keeps the last
    DLBY.set(m.key,m);
    // every box around a mark counts it, for the chips a box shows when it is too small to read
    const at=N[m.key]?m.key:(N[m.key+'#sig']?m.key+'#sig':''); if(!at) return;
    anc(at).slice(1).forEach(a=>{const c=DLIN.get(a)||{}; c[m.mark]=(c[m.mark]||0)+1; DLIN.set(a,c);});});
  DLGONE.forEach((l,p)=>anc(p).forEach(a=>{const c=DLIN.get(a)||{}; c.removed=(c.removed||0)+l.length; DLIN.set(a,c);}));
  dlHead(); loop(); return DL?DL.marks.length:0;}

// ---- the header: which change, and its counts; touching it opens what the change did ----
const dlStyle=document.createElement('style');
dlStyle.textContent=`
#dlhead{position:absolute;left:50%;top:56px;transform:translateX(-50%);max-width:calc(100% - 24px);display:flex;gap:8px;align-items:center;
  padding:6px 12px;border-radius:10px;background:var(--panel);border:1px solid var(--line);box-shadow:0 4px 14px var(--shadow);
  font:12px var(--mono,monospace);color:var(--fg);cursor:pointer;z-index:5;white-space:nowrap;overflow:hidden}
#dlhead .t{overflow:hidden;text-overflow:ellipsis;min-width:0}
#dlhead .t b{font-weight:600}#dlhead .s{color:var(--muted)}
#dlhead .c{display:inline-block;padding:1px 7px;border-radius:9px;font-weight:600;color:var(--panel)}
.card .dl h4 .c,.card .dlsum .c{display:inline-block;padding:0 6px;border-radius:8px;color:var(--panel);font-weight:600}
.card .dl .f{color:var(--muted)}.card .dl .p{color:var(--warn,var(--accent))}
.card .dlsum .gone{text-decoration:line-through;opacity:.75}
.card .dlh .e{display:flex;gap:8px}.card .dlh .e .r{color:var(--muted)}`;
document.head.appendChild(dlStyle);
const dlHeadEl=document.createElement('div'); dlHeadEl.id='dlhead'; dlHeadEl.hidden=true; stage.appendChild(dlHeadEl);
dlHeadEl.onclick=()=>dlSummary();
// under the page's tools, wherever they wrap to
const dlPlace=()=>{const t=document.querySelector('.tools'); if(!t) return; const s=stage.getBoundingClientRect(), r=t.getBoundingClientRect();
  dlHeadEl.style.top=Math.max(8,Math.round(r.bottom-s.top+6))+'px';};
new ResizeObserver(dlPlace).observe(stage);
function dlChips(counts){return Object.entries(counts||{}).sort((a,b)=>DL_ORDER.indexOf(a[0])-DL_ORDER.indexOf(b[0]))
  .map(([m,n])=>`<span class="c" style="background:${dlCol(m)}">${DL_SIGN[m]||''} ${n}</span>`).join('');}
function dlHead(){if(!DL){dlHeadEl.hidden=true; return;} const a=DL.after||{}, b=DL.before||{};
  const what=a.title||a.revision||'this change', since=b.revision?` · since ${esc(String(b.revision).slice(0,10))}`:'';
  const who=[a.author,a.date].filter(Boolean).map(esc).join(' · ');
  dlHeadEl.innerHTML=`<span class="t"><b>${esc(what)}</b> <span class="s">${who}${since}</span></span>${dlChips(a.counts)}`;
  dlHeadEl.hidden=false; dlPlace();}

// ---- what a closed block shows of a change (DS-1162) ----
// a block the reader's level keeps closed shows what changed inside it: framed in its own mark's colour, else in the
// first of what changed inside by DL_ORDER, with a count of each; a block nothing touched shows nothing
function dlBlock(inside,own){const parts=DL_ORDER.filter(k=>inside&&inside[k]); if(!parts.length&&!own) return null;
  return {mark:own?own.mark:parts[0],parts:parts.map(k=>[k,inside[k]])};}
// ---- what a closed block shows of a change: end ----
// ---- on the canvas: marked boxes and rows tinted, a box too small to read says what changed inside, ghosts ----
function dlDraw(){DLHIT=[]; if(!DL) return; ctx.save();
  ORDER.forEach(id=>{const n=N[id]; if(!n||n.hidden||!visible(n)) return; if(n.kind==='row'&&!visible(N[n.parent])) return;
    const m=dlMarkOf(id), b=scr(n); if(!onScreen(b)) return;
    if(m){const col=dlCol(m.mark); if(n.kind==='row'){ctx.globalAlpha=.22; ctx.fillStyle=col; ctx.fillRect(b.x,b.y,b.w,b.h); ctx.globalAlpha=1;
        ctx.fillStyle=col; ctx.fillRect(b.x,b.y,3,b.h);}
      else {rr(b.x-3,b.y-3,b.w+6,b.h+6,8); ctx.globalAlpha=.1; ctx.fillStyle=col; ctx.fill(); ctx.globalAlpha=1; ctx.strokeStyle=col; ctx.lineWidth=2.4;
        if(m.proposed) ctx.setLineDash([6,4]); ctx.stroke(); ctx.setLineDash([]);}}
    const inside=DLIN.get(id); if(inside&&n.kind!=='row'&&b.w>=70&&b.w<240&&!(typeof CLOSED!=='undefined'&&CLOSED.has(id))){const parts=DL_ORDER.filter(k=>inside[k]);
      ctx.font=`600 10.5px ${K.mono}`; let x=b.x+b.w-6; const y=b.y+5;
      parts.slice().reverse().forEach(k=>{const t=DL_SIGN[k]+inside[k], w=ctx.measureText(t).width+10; x-=w+3; if(x<b.x+4) return;
        rr(x,y,w,16,8); ctx.fillStyle=dlCol(k); ctx.fill(); text(t,x+5,y+12,10.5,K.panel,'600');});}});
  // a closed block (the viewer's levels) holds what changed inside it: its frame in the change's colour and its counts, sized to the block
  if(typeof CLOSED!=='undefined') CLOSED.forEach(id=>{const n=N[id]; if(!n||INSIDE.has(id)) return; const k=dlBlock(DLIN.get(id),dlMarkOf(id)); if(!k) return; const b=scr(n); if(!onScreen(b)||b.w<12) return;
    const inside=DLIN.get(id)||{}, parts=k.parts.map(x=>x[0]), col=dlCol(k.mark); ctx.strokeStyle=col; ctx.lineWidth=Math.max(2,Math.min(5,b.w*.006)); ctx.globalAlpha=.95;
    ctx.strokeRect(b.x-2,b.y-2,b.w+4,b.h+4); ctx.globalAlpha=.07; ctx.fillStyle=col; ctx.fillRect(b.x,b.y,b.w,b.h); ctx.globalAlpha=1;
    const px=Math.max(10,Math.min(26,b.w*.04)); if(b.w<px*4) return; ctx.font=`700 ${px}px ${K.mono}`; let x=b.x+b.w-px*.4; const y=b.y+px*.4, h=px*1.5;
    parts.slice().reverse().forEach(k=>{const t=DL_SIGN[k]+inside[k], w=ctx.measureText(t).width+px*.9; x-=w+px*.25; if(x<b.x+4) return;
      ctx.fillStyle=dlCol(k); ctx.fillRect(x,y,w,h); ctx.fillStyle=K.panel; ctx.textBaseline='middle'; ctx.fillText(t,x+px*.45,y+h/2); ctx.textBaseline='alphabetic';});});
  // what went, as dashed ghosts under the box that held it, no layout of their own: four, then a count
  DLGONE.forEach((list,p)=>{const n=N[p]; if(!n||n.hidden||!visible(n)) return; const b=scr(n); if(!onScreen(b)||b.w<80) return;
    ctx.font=`11px ${K.mono}`; const shown=list.slice(0,4); let y=b.y+b.h+6;
    shown.concat(list.length>4?[{more:list.length-4}]:[]).forEach(m=>{const t=m.more?`and ${m.more} more gone`:'− '+(m.name||String(m.key).split(/::|@/).pop());
      const w=Math.min(b.w-8,ctx.measureText(t).width+14), x=b.x+8;
      ctx.setLineDash([4,3]); rr(x,y,w,18,6); ctx.fillStyle=K.panel; ctx.fill(); ctx.strokeStyle=K.bad; ctx.lineWidth=1.2; ctx.stroke(); ctx.setLineDash([]);
      ctx.save(); ctx.beginPath(); ctx.rect(x,y,w,18); ctx.clip(); text(t,x+7,y+13,11,K.bad); ctx.restore();
      DLHIT.push({key:m.more?'':m.key,parent:p,x,y,w,h:18}); y+=22;});});
  ctx.restore();}
const dlDraw0=draw; draw=function(){dlDraw0(); dlDraw();};
const dlTap0=tap;
tap=function(X,Y){const g=DLHIT.find(r=>X>=r.x&&X<=r.x+r.w&&Y>=r.y&&Y<=r.y+r.h);
  if(g){if(g.key) dlGone(g.key); else dlSummary(g.parent); return;} dlTap0(X,Y);};

// ---- the card: a marked node says what happened to it; nothing selected, what the change did ----
function dlChange(m){if(!m) return ''; const col=dlCol(m.mark);
  let h=`<section class="dl"><h4>Change <span class="c" style="background:${col}">${DL_SIGN[m.mark]||''} ${esc(m.mark)}</span></h4>`;
  if(m.was&&m.was.length) h+=`<div>was <b>${m.was.map(esc).join(', ')}</b>${m.rule?` <span class="f">by ${esc(m.rule)}</span>`:''}</div>`;
  if(m.proposed) h+=`<div class="p">proposed: a person confirms this pair</div>`;
  if(m.fields&&m.fields.length) h+=`<div class="f">fields: ${m.fields.map(esc).join(', ')}</div>`;
  const near=(DL.links||[]).filter(l=>l.from===m.key||l.to===m.key);
  if(near.length) h+=near.slice(0,10).map(l=>`<div class="f">${l.mark==='added'?'+':'−'} ${esc(l.kind)} ${esc(l.from===m.key?'→ '+(N[l.to]?qual(l.to):l.to):'← '+(N[l.from]?qual(l.from):l.from))}</div>`).join('');
  const fs=['added','changed','removed'].flatMap(k=>((DL.findings||{})[k]||[]).filter(f=>f.subject===m.key||(f.keys||[]).includes(m.key)).map(f=>({...f,how:k})));
  if(fs.length) h+=fs.slice(0,8).map(f=>`<div class="f">§ ${esc(f.how)} ${esc(f.code)}${f.cause?` <span class="p">${esc(f.cause)}</span>`:''}</div>`).join('');
  return h+'</section>';}
function dlHistory(key,events){const ev=events||(DL&&DL.histories&&DL.histories[key])||[]; if(!ev.length) return '';
  return `<section class="dlh"><h4>History <span class="n">${ev.length}</span></h4>`+ev.map(e=>`<div class="e"><span class="r">${esc(String(e.revision||'').slice(0,10))}</span>`+
    `<span>${esc(e.happened)}${e.fields&&e.fields.length?' '+esc(e.fields.join(', ')):''}${e.happened==='matched'&&e.key?' → '+esc(e.key):''}${e.rule&&e.happened==='matched'?` <span class="r">${esc(e.rule)}</span>`:''}</span></div>`).join('')+`</section>`;}
const dlSelect0=select;
select=function(id){dlSelect0(id); if(!DL||!id) return; const m=dlMarkOf(id), h=dlHistory(m?m.key:id); if(!m&&!h) return;
  const hd=card.querySelector('.hd'); if(hd) hd.insertAdjacentHTML('afterend',dlChange(m)+h);};
// a key no node shows (it went, or another mode names it): its own card
function dlGone(key,events){const m=DL&&DL.marks.find(x=>x.key===key)||{key,mark:'',name:''}; SEL=null;
  card.innerHTML=`<div class="hd"><div><div class="st">${esc(m.kind||'')}${dlWhere(key)?' · '+esc(dlWhere(key)):''}</div><b>${esc(dlName(m))}</b></div>`+
    `<span class="acts"><button data-dlsum="1" aria-label="What changed">←</button><button class="x" data-close="1" aria-label="Close">×</button></span></div>`+
    (m.mark?dlChange(m):'')+dlHistory(key,events);
  card.hidden=false; dock(true); if(N[m.parent]) frameIds([m.parent]); loop();}
function dlSummary(within){if(!DL) return; SEL=null; const a=DL.after||{};
  const inBox=m=>!within||m.key===within||anc(N[m.key]?m.key:m.parent).includes(within)||m.parent===within;
  let h=`<div class="hd"><div>${within&&N[within]?`<div class="st">${esc(N[within].label)}</div>`:''}<b>${esc(a.title||a.revision||'this change')}</b></div>`+
    `<span class="acts"><button class="x" data-close="1" aria-label="Close">×</button></span></div>`;
  DL_ORDER.forEach(k=>{const ms=DL.marks.filter(m=>m.mark===k&&inBox(m)); if(!ms.length) return;
    h+=`<section class="dlsum"><h4><span class="c" style="background:${dlCol(k)}">${DL_SIGN[k]}</span> ${DL_WORD[k]} <span class="n">${ms.length}</span></h4>`+
      ms.slice(0,60).map(m=>`<div class="rel${k==='removed'?' gone':''}" ${N[m.key]?`data-node="${esc(m.key)}"`:`data-dlkey="${esc(m.key)}"`}>${esc(dlName(m))}<span class="mod">${esc(m.kind||'')}</span></div>`).join('')+
      (ms.length>60?`<div class="n">and ${ms.length-60} more</div>`:'')+`</section>`;});
  const fs=['added','changed','removed'].flatMap(k=>((DL.findings||{})[k]||[]).map(f=>({...f,how:k})));
  if(!within&&fs.length) h+=`<section class="dlsum"><h4>Findings <span class="n">${fs.length}</span></h4>`+fs.slice(0,40).map(f=>
    `<div class="rel" ${N[f.subject]?`data-node="${esc(f.subject)}"`:''}>${esc(f.how)} <b>${esc(f.code)}</b> ${esc(N[f.subject]?qual(f.subject):f.subject)}<span class="mod">${esc(f.cause||'')}</span></div>`).join('')+`</section>`;
  if(!DL.marks.length&&!fs.length) h+=`<section><div class="n">nothing changed</div></section>`;
  card.innerHTML=h; card.hidden=false; dock(true); if(within) frameIds([within]); loop();}
card.addEventListener('click',e=>{const k=e.target.closest('[data-dlkey]'); if(k){e.stopPropagation(); dlGone(k.dataset.dlkey); return;}
  if(e.target.closest('[data-dlsum]')){e.stopPropagation(); dlSummary();}},true);

window.DS_DELTA={set:dlSet, clear:()=>dlSet(null), get overlay(){return DL;}, summary:dlSummary, frame:()=>dlFrame(false),
  history:{open(key,events){if(N[key]&&!events){select(key); frameIds([key]); return 'node';} dlGone(key,events); return 'card';}}};
// what the change touched, framed in the room the card leaves: the marked boxes and the boxes that lost something
// (at once when the page opens, so it never shows the scene cut by the card first)
function dlFrame(now){if(!DL) return false; const ids=new Set(); DLBY.forEach((m,k)=>{if(N[k]) ids.add(k); else if(N[k+'#sig']) ids.add(k+'#sig');});
  DLGONE.forEach((l,p)=>ids.add(p)); if(!ids.size) return false; if(!now) return frameIds([...ids]);
  const hit=[...ids].map(i=>N[i]).filter(Boolean).map(n=>n.kind==='row'?N[n.parent]:n); if(!hit.length) return false;
  const r=hit.reduce((u,n)=>union(u,{x:n.x,y:n.y,w:n.w,h:n.h}),{x:hit[0].x,y:hit[0].y,w:hit[0].w,h:hit[0].h});
  resize(); Object.assign(cam,fit(r,.35)); loop(); return true;}
// the page opens on what the change did, framed on it in the room the docked card leaves, unless it was asked to open on something
if(typeof DELTA!=='undefined'){dlSet(await dlInflate(DELTA)); if(DL&&!FOCUS.length){dlSummary(); dlFrame(true);}}
