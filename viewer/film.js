// The replay (DS-1082, delta roadmap step 9): a model's history played step by step over the scene, the camera still.
// A tool puts this file into a page with LIVES (the global map's), after globalmap.js and before delta.js. Each step's
// touched boxes become an overlay the delta's mode draws (window.DS_DELTA.set): added, changed, moved, matched as
// renamed (with the key it was), and removed as a ghost under the box that held it when the scene still holds that box. A box removed long
// ago has no box to stand in; the map shows it and the step's card lists it. The steps are walked on the map's bar.
if(typeof LV!=='undefined'&&LV.boxes.length&&window.dsMap){
const FM_MARK={added:'added',changed:'changed',moved:'moved',removed:'removed',matched:'renamed'};
let fmOn=false;
function fmOverlay(s){
  const marks=[], counts={};
  for(const [i,how] of LV.touched[s]||[]){
    const b=LV.boxes[i], m={key:b.key, mark:FM_MARK[how]||'changed', kind:b.kind};
    if(how==='removed') m.parent=b.parent>=0?LV.boxes[b.parent].key:'';
    if(how==='matched'){const w=(b.was||[]).find(r=>r[0]===s); if(w) m.was=[w[1]];}  // the key it had before this step
    marks.push(m); counts[m.mark]=(counts[m.mark]||0)+1;
  }
  return {marks, links:[], findings:{}, before:s>0?{revision:LV.steps[s-1]}:{}, after:{revision:LV.steps[s], counts}};
}
function fmShow(s){if(fmOn&&window.DS_DELTA) DS_DELTA.set(fmOverlay(s));}
dsMap.onStep(fmShow);
const fmBtn=document.createElement('button'); fmBtn.id='filmbtn'; fmBtn.textContent='replay'; fmBtn.setAttribute('aria-pressed','false');
fmBtn.title='the history played step by step over the design';
function fmSet(on){fmOn=on; fmBtn.setAttribute('aria-pressed',String(on)); dsMap.film(on);
  if(on) fmShow(dsMap.step()); else if(window.DS_DELTA) DS_DELTA.clear();}
fmBtn.onclick=()=>fmSet(!fmOn);
const fmMap=document.getElementById('gmapbtn'); if(fmMap) fmMap.after(fmBtn); else document.body.appendChild(fmBtn);
document.getElementById('gmapbtn')?.addEventListener('click',()=>{if(fmOn){fmOn=false; fmBtn.setAttribute('aria-pressed','false'); if(window.DS_DELTA) DS_DELTA.clear();}});
window.dsFilm={set:fmSet, overlay:fmOverlay};
if(new URLSearchParams(location.search).has('replay')) setTimeout(()=>fmSet(true));  // after the delta's mode, which comes last
}
