process.env.SHOTS=process.env.SHOTS||'/tmp/claude-0/s/936695750120/scratchpad/t1car/shots/mine';
process.env.NODE_PATH='/usr/local/lib/node_modules_global';require('module').Module._initPaths();
const K=module.exports=require('/tmp/claude-0/s/936695750120/scratchpad/t1car/repo/Web/tests/phase2/kit.js');
// sit in the nearest car of a kind
K.sit=g=>g.run(()=>{ window.C={}; const s=T.s,d=T.d,M=nr.R.m; C.list=()=>{const L=[];nr.R.cars((H,p)=>{L.push({id:H[p],model:H[p+2],x:H[p+3],y:H[p+4],yaw:H[p+5],v:H[p+6],by:H[p+25],mine:H[p+21]&16});});return L;};
 C.take=(ok=c=>c.model<3)=>{const L=C.list().filter(c=>c.by===0&&!c.mine&&Math.abs(c.v)<.1&&ok(c)).sort((a,b)=>Math.hypot(a.x-s.x,a.y-s.y)-Math.hypot(b.x-s.x,b.y-s.y)); for(const c of L)for(const e of[1,-1]){const x=c.x-Math.cos(c.yaw)*1.6*e,y=c.y-Math.sin(c.yaw)*1.6*e;if(!M._nj_free(x,y,0,1.75))continue;nr.R.place(x,y,0);nr.R.read();nr.job.rig.reset();T.step(4);T.look(c.x,c.y,1,30);if(d.near<0)continue;T.down('KeyE');T.step(140,()=>!d.in);T.up();T.step(50);if(d.in)return c;} return null;};
 C.put=(x,y,w)=>{T.up();M._nj_car(x,y,w);T.step(2);nr.parts.cars.set=false;T.step(20);};
 C.out=()=>{T.up();T.down('Space');T.step(20);T.up();T.tap('KeyE');T.step(100);return !d.in;};
});
