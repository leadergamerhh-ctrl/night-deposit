const K=require('/home/user/NickelRain/Web/tests/phase2/kit.js');
const V=process.argv.slice(2).map(a=>a.split(',').map(Number));
(async()=>{const g=await K.open('?roam',{w:480,h:270,wait:240000});
 for(const v of V){const r=await g.p.evaluate(v=>{const W=256,app=nr,st=app.street,d=st.d,TH=app.THREE,r=app.view.r,H=Math.round(W*9/16),rt=new TH.WebGLRenderTarget(W,H),cam=new TH.PerspectiveCamera(80,W/H,.05,320),J=d.meta,N=Object.keys(J.models);
  st.ro.visible=st.so.visible=false;st.skyO.visible=false;if(d.sm)d.sm.visible=true;
  const [x,y,h,yaw]=v,pitch=h<2?-.16:h<3?-.2:-.34;cam.position.set(x,h-(h>2?.13:0),-y);cam.rotation.set(pitch,yaw,0,'YXZ');cam.updateMatrixWorld(true);
  const shot=(c)=>{const b=new Uint8Array(W*H*4);d.cull=c;d.update(cam,1,1/60);r.setRenderTarget(rt);r.setClearColor(0xff00ff,1);r.clear();r.render(app.view.scene,cam);r.readRenderTargetPixels(rt,0,0,W,H,b);return b;};
  const diff=(a,b)=>{let q=0,lo=999,hi=0;for(let i=0;i<a.length;i+=4)if(Math.abs(a[i]-b[i])+Math.abs(a[i+1]-b[i+1])+Math.abs(a[i+2]-b[i+2])>46){q++;const yy=(i/4/W)|0;lo=Math.min(lo,yy);hi=Math.max(hi,yy);}return [q,lo,hi];};
  shot(true);const A=shot(true),ids=o=>{const s=new Set();for(const q of d.ring)for(const i of q.ids)s.add(i+(q.mesh.layers.mask&1?0:100000));return s;},a=ids(),B=shot(false),b=ids(),miss=[...b].filter(i=>!a.has(i)&&i%100000<d.n);
  const out=[];for(const i of new Set(miss.map(i=>i%100000))){d.on[i]=0;const C=shot(false);d.on[i]=1;const q=diff(B,C);if(q[0]>3){const t=J.inst[i];out.push([N[t[0]],t[1],t[2],'dist '+Math.hypot(t[1]-x,t[2]-y).toFixed(0),'px '+q,(b.has(i)?'direct ':'')+(b.has(i+100000)?'mirror':'')]);}}
  d.cull=true;return [v,diff(A,B),'missing in view',miss.length,out.sort((p,q)=>+q[4].slice(3).split(',')[0]-+p[4].slice(3).split(',')[0]).slice(0,8)];},v);console.log(JSON.stringify(r).replace(/\],\[/g,'],\n   ['));}
 console.log(JSON.stringify(await g.close()));})();
