// The walkthroughs' mode of the viewer (DS-470, built as DS-447 v3): ds puts this file into a page only when its
// workspace writes a walkthrough, after walkplayer.js, inside the viewer's own code, and DRAWINGS beside the scene
// (every diagram as `ds render <ws> <D> -f svg` draws it). The player is walkplayer.js's, shared with the playground
// (DS-696); a sequence step hands its behaviour to the tour replay, over the map.
const WALKS=walkDecode(await unpack(PACKED));
const DRAWN=await (async()=>{try{return JSON.parse(await new Response(new Blob([Uint8Array.from(atob(DRAWINGS),c=>c.charCodeAt(0))]).stream()
  .pipeThrough(new DecompressionStream('deflate'))).text());}catch(e){return {};}})();
if(WALKS.length){
// a walkthrough plays in the viewer's own diagram view (scene.html, wkOpen); the drawings ride in the page, so it plays
// without a server too
DRAWNMAP=DRAWN; WALKS_=WALKS;
WALKLIST=WALKS.map(w=>({name:w.name,title:w.title||w.name,steps:w.steps.length,nodes:[...new Set(w.steps.flatMap(x=>[x.focus,x.highlight,x.at].flat().filter(Boolean)))]})); try{drawPtabs(); tellPanel();}catch(e){}
WALKOPEN=(name,k)=>wkOpen(name,k||0);
// the mode's button, in the toolbar: the list of diagrams when the tool declares one, walkthroughs first
const wkBtn=document.createElement('button'); wkBtn.id='walks'; wkBtn.textContent='walkthroughs';
document.getElementById('filters').after(wkBtn); const wkList=VIEW.panels.find(p=>p.of==='diagrams');
wkBtn.onclick=()=>WALKS.length===1||!wkList?wkOpen(WALKS[0].name,0):openPanel(wkList.name);
// a page opened on a walkthrough plays it: ds render <ws> WALK_X -f html, or ?walk=WALK_X&step=N
const wkQ=new URLSearchParams(location.search), wkName=wkQ.get('walk')||(FOCUS.length===1&&WALKS.find(w=>'diagram:'+w.name===FOCUS[0])?FOCUS[0].slice(8):'');
if(wkName) wkOpen(wkName,Math.max(0,(+wkQ.get('step')||1)-1));
}
