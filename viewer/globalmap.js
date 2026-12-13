// The global map (DS-1082, delta roadmap step 9): every box a model ever held over its history, one stable
// squarified treemap over the union of its versions, each tile its box's life. A tool puts this file into a page only
// with LIVES beside the scene (a timeline's Lives::write, packed); a page without them is written as it was. A step
// shows the boxes alive then, the ones gone faded, the ones not yet written hidden, and what the step did to each box
// in colour. Touching a tile the scene still holds frames it there. The strip of step 8 drives it through
// window.dsMap.go(step) once it lands; until then the map carries its own slider. The replay walks the steps on the
// map's bar alone (dsMap.film) and hears each one (dsMap.onStep). A page that carries the Delta tab (DS-1153) and no
// LIVES starts it late: the tab hands it the lives the session gives (dsMap.load), once.
let LV={boxes:[],steps:[],touched:[]};
function gmStart(lives){
if(!lives||!Array.isArray(lives.boxes)||!lives.boxes.length||!Array.isArray(lives.steps)||!lives.steps.length) return false;
LV=lives;
const gmStyle=document.createElement('style');
gmStyle.textContent=`#gmap{position:absolute;inset:0;z-index:2;background:var(--bg);display:none;flex-direction:column}
#gmap.open{display:flex}#gmap svg{flex:1;width:100%;min-height:0}
#gmap rect{stroke:var(--line);stroke-width:1}#gmap .box rect{fill:var(--panel)}#gmap .holder>rect{fill:none}
#gmap .gone{opacity:.22}#gmap .unborn{display:none}
#gmap .added>rect{fill:var(--ok)}#gmap .removed>rect{fill:var(--bad)}#gmap .changed>rect{fill:var(--warn)}
#gmap .matched>rect{fill:var(--k-interface)}#gmap .moved>rect{fill:var(--line)}
#gmap .holder.added>rect,#gmap .holder.removed>rect,#gmap .holder.changed>rect,#gmap .holder.matched>rect,#gmap .holder.moved>rect{fill:none;stroke-width:3}
#gmap .holder.added>rect{stroke:var(--ok)}#gmap .holder.removed>rect{stroke:var(--bad)}#gmap .holder.changed>rect{stroke:var(--warn)}
#gmap .holder.matched>rect{stroke:var(--k-interface)}#gmap .holder.moved>rect{stroke:var(--fg)}
#gmap text{font-size:11px;fill:var(--fg);pointer-events:none}#gmap g{cursor:pointer}
#gmap .bar{display:flex;align-items:center;gap:10px;padding:8px 12px;border-top:1px solid var(--line);font-size:13px}
#gmap.film{display:flex;top:auto;background:transparent;pointer-events:none}#gmap.film svg{display:none}
#gmap.film .bar{pointer-events:auto;background:var(--panel)}body.filming .mini{bottom:58px}#gmap .bar input{flex:1}#gmap .bar button{height:30px;padding:0 10px;border-radius:8px;border:1px solid var(--line);
background:var(--panel);color:var(--fg);font:inherit;cursor:pointer}#gmap .what{opacity:.8;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:40%}`;
document.head.appendChild(gmStyle);
const gm=document.createElement('div'); gm.id='gmap';
gm.innerHTML='<svg role="img" aria-label="every box the design ever held"></svg><div class="bar">'+
  '<button class="gplay" aria-label="Play">▶</button><input type="range" min="0" step="1" aria-label="step">'+
  '<span class="where"></span><span class="what"></span></div>';
document.body.appendChild(gm);
const gSvg=gm.querySelector('svg'), gRange=gm.querySelector('input'), gWhere=gm.querySelector('.where'), gWhat=gm.querySelector('.what');
gRange.max=String(LV.steps.length-1);
const gKids={}; LV.boxes.forEach((b,i)=>{(gKids[b.parent]=gKids[b.parent]||[]).push(i);});
const gWeight=[]; const gw=i=>gWeight[i]!=null?gWeight[i]:(gWeight[i]=LV.boxes[i].weight+(gKids[i]||[]).reduce((s,k)=>s+gw(k),0));
const gShort=k=>{const c=k.lastIndexOf('::'), a=k.lastIndexOf('@'); return k.slice(Math.max(c<0?0:c+2,a<0?0:a+1));};
const gAlive=(b,s)=>b.life.some(([f,t])=>f<=s&&s<t), gBorn=(b,s)=>b.life[0][0]<=s;
// squarified (Bruls et al.): rows that keep the worst aspect ratio lowest, the heaviest first
function gSquarify(ids,x,y,w,h,out){
  if(!ids.length||w<=1||h<=1) return;
  const total=ids.reduce((s,i)=>s+gw(i),0), scale=w*h/total;
  const items=ids.map(i=>({i,a:gw(i)*scale})).sort((p,q)=>q.a-p.a);
  const worst=(row,side)=>{let s=0,mx=0,mn=Infinity;for(const r of row){s+=r.a;mx=Math.max(mx,r.a);mn=Math.min(mn,r.a);}
    return Math.max(side*side*mx/(s*s),s*s/(side*side*mn));};
  let row=[];
  while(items.length){
    const side=Math.min(w,h), next=items[0];
    if(!row.length||worst(row.concat(next),side)<=worst(row,side)){row.push(items.shift());continue;}
    [x,y,w,h]=gLay(row,x,y,w,h,out); row=[];
  }
  if(row.length) gLay(row,x,y,w,h,out);
}
function gLay(row,x,y,w,h,out){
  const s=row.reduce((t,r)=>t+r.a,0);
  if(w>=h){const cw=s/h;let yy=y;for(const r of row){const rh=r.a/cw;out.push([r.i,x,yy,cw,rh]);yy+=rh;}return [x+cw,y,w-cw,h];}
  const ch=s/w;let xx=x;for(const r of row){const rw=r.a/ch;out.push([r.i,xx,y,rw,ch]);xx+=rw;}return [x,y+ch,w,h-ch];
}
function gPlace(ids,x,y,w,h,out){
  const here=[]; gSquarify(ids,x,y,w,h,here);
  for(const t of here){out.push(t); const [i,tx,ty,tw,th]=t, kids=gKids[i];
    if(kids&&tw>24&&th>30) gPlace(kids,tx+3,ty+16,tw-6,th-19,out);}
}
const gEls=[];
function gLayout(){
  const W=gSvg.clientWidth, H=gSvg.clientHeight; if(!W||!H) return;
  gSvg.setAttribute('viewBox',`0 0 ${W} ${H}`); gSvg.textContent='';
  const ns='http://www.w3.org/2000/svg', out=[]; gPlace(gKids[-1]||[],2,2,W-4,H-4,out);
  gEls.length=0;
  for(const [i,x,y,w,h] of out){
    const b=LV.boxes[i], g=document.createElementNS(ns,'g'), r=document.createElementNS(ns,'rect');
    g.setAttribute('class',gKids[i]?'holder':'box'); g.dataset.key=b.key;
    r.setAttribute('x',x);r.setAttribute('y',y);r.setAttribute('width',Math.max(0,w));r.setAttribute('height',Math.max(0,h));
    g.appendChild(r);
    if(w>36&&h>14){const t=document.createElementNS(ns,'text');t.setAttribute('x',x+4);t.setAttribute('y',y+12);
      t.textContent=gShort(b.key).slice(0,Math.floor(w/6.5));g.appendChild(t);}
    const title=document.createElementNS(ns,'title'); title.textContent=b.key+' · '+b.kind; g.appendChild(title);
    g.onclick=()=>gPick(i); gSvg.appendChild(g); gEls[i]=g;
  }
  gPaint(+gRange.value);
}
function gPaint(s){
  const touched={}; for(const [i,how] of LV.touched[s]||[]) touched[i]=how;
  LV.boxes.forEach((b,i)=>{const g=gEls[i]; if(!g) return; const base=gKids[i]?'holder':'box';
    g.setAttribute('class',base+(gAlive(b,s)?'':gBorn(b,s)?' gone':' unborn')+(touched[i]?' '+touched[i]:''));});
  gWhere.textContent=`${s+1} / ${LV.steps.length} · ${String(LV.steps[s]).slice(0,10)}`;
  const n=(LV.touched[s]||[]).length; gWhat.textContent=n?`${n} box${n===1?'':'es'} touched`:'';
  gHear.forEach(f=>f(s));
}
const gHear=[];
function gPick(i){
  const b=LV.boxes[i];
  if(typeof N!=='undefined'&&N[b.key]){gOpen(false); window.DS_VIEW&&DS_VIEW.frameAny([b.key]); window.dsViewer&&dsViewer.select(b.key); return;}
  gWhat.textContent=`${b.key}: lived ${b.life.map(([f,t])=>`${f+1}–${t}`).join(', ')} of ${LV.steps.length}`;
}
function gGo(s){s=Math.max(0,Math.min(LV.steps.length-1,s|0)); gRange.value=String(s); gPaint(s);}
let gTimer=null; const gPlayBtn=gm.querySelector('.gplay');
function gStop(){clearInterval(gTimer);gTimer=null;gPlayBtn.textContent='▶';}
gPlayBtn.onclick=()=>{if(gTimer){gStop();return;} if(+gRange.value>=LV.steps.length-1) gGo(0);
  gPlayBtn.textContent='⏸'; gTimer=setInterval(()=>{if(+gRange.value>=LV.steps.length-1){gStop();return;} gGo(+gRange.value+1);},250);};
gRange.oninput=()=>{gStop();gPaint(+gRange.value);};
const gBtn=document.createElement('button'); gBtn.id='gmapbtn'; gBtn.textContent='map'; gBtn.setAttribute('aria-pressed','false');
gBtn.title='every box the design ever held, over its history';
function gOpen(on){gm.classList.remove('film'); document.body.classList.remove('filming'); gm.classList.toggle('open',on); gBtn.setAttribute('aria-pressed',String(on)); if(on) gLayout(); else gStop();}
// the bar alone, over the scene: another mode walks the steps on it (the replay)
function gFilm(on){gOpen(false); document.body.classList.toggle('filming',on); gm.classList.toggle('film',on); gm.classList.toggle('open',on); if(on) gPaint(+gRange.value);}
gBtn.onclick=()=>gOpen(!gm.classList.contains('open'));
const gIso=document.getElementById('iso'); if(gIso) gIso.after(gBtn); else document.body.appendChild(gBtn);
window.addEventListener('resize',()=>{if(gm.classList.contains('open')) gLayout();});
gRange.value=String(LV.steps.length-1);
window.dsMap={go:gGo, open:gOpen, film:gFilm, onStep:f=>gHear.push(f), step:()=>+gRange.value, steps:LV.steps.length, load:()=>false};
if(new URLSearchParams(location.search).has('map')) gOpen(true);
return true;
}
if(typeof LIVES!=='undefined') gmStart(JSON.parse(await new Response(new Blob([Uint8Array.from(atob(LIVES),c=>c.charCodeAt(0))]).stream()
  .pipeThrough(new DecompressionStream('deflate'))).text()));
else window.dsMap={load:gmStart};
