const K=require('./car_lib.js'),{row}=K;
K.main('pocket',async()=>{const g=await K.open('?roam',{w:960,h:540}); await K.sit(g);
 const S=[[-81.8,28.8,-86],[-79.9,28.8,-105],[-76.1,28.4,-104],[-82.3,28.7,-79],[-83.8,25.0,12],[-83.0,28.4,-73],[-82.2,28.7,-88]]; let k=0;
 for(const [x,y,a] of S){ const r=await g.run(async([x,y,a])=>{ if(!T.d.in){nr.roam();T.step(20);if(!C.take())return'no car';} C.put(x,y,a/57.3); const out=C.out(); const p=[T.s.x,T.s.y]; return {out,p,car:C.list().filter(c=>Math.hypot(c.x-x,c.y-y)<2).map(c=>[c.x,c.y,c.model])};},[x,y,a]); await g.run(()=>{T.face(0,-.3);}); await g.pic('pocket_'+(++k));
  const q=await g.run(()=>{const s=T.s,x0=s.x,y0=s.y;let far=0,cl=0;const P=T.route(-91,27.12,{keys:['KeyW','ShiftLeft'],n:240});const a=[s.x,s.y];let n=0;for(let i=0;i<24&&far<3;i++){T.face(i*Math.PI/12,0,30);T.down('KeyW','ShiftLeft');T.step(70,()=>{if(s.climb>0)cl++;far=Math.max(far,Math.hypot(s.x-x0,s.y-y0));});T.up();n++;}return{left:P,after:a,far,cl,dirs:n,end:[s.x,s.y],h:s.floor,near:T.d.near};});
  row(`${x} ${y} ${a}`,JSON.stringify(r)+' '+JSON.stringify(q),'gets away',q.left<1||q.far>=3); }
 await K.done(g,'pocket');});
