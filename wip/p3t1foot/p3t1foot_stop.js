// foot tester: walk with the keys into drawn things the rules leave open, pictures on the way
const K=require('./repo/Web/tests/phase2/kit.js');
const V=[['stop_velvet',[13.7,-4],[13.7,3]],['stop_velvet_side',[16.5,-0.6],[13.0,-0.35]],['stop_barrier',[52,64],[52,75]],['stop_cafe',[28.4,52],[28.4,45]],['corner_a',[21.0,-1.5],[20.7,2]],
];
(async()=>{const g=await K.open('?roam',{w:1280,h:720,wait:240000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});
 for(const [n,p,q] of V){const r=await g.run(([p,q])=>{T.up();const w=Math.atan2(-(q[0]-p[0]),q[1]-p[1]);nr.R.place(p[0],p[1],w);nr.R.read();nr.job.yaw=w;nr.job.pitch=0;nr.job.rig.reset();nr.view.fade=0;T.step(4);T.walk(q[0],q[1],{near:.06,n:200});T.rest(20);const c=nr.view.cam.position;return [p,'to',[nr.R.s.x,nr.R.s.y].map(a=>+a.toFixed(2)),'eye',[c.x,-c.z,c.y].map(a=>+a.toFixed(2))];},[p,q]);console.log(n,JSON.stringify(r));await g.pic(n);}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
