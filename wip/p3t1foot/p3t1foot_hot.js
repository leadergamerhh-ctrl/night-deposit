// foot tester: walk with the keys into drawn things the rules leave open, pictures on the way
const K=require('./repo/Web/tests/phase2/kit.js');
const V=[['hot_lantern',[28.6,-4],[28.6,-1.5]],['hot2_mid',[-12.9,52.5],[-12.9,50.3]],['hot2_stop',[-12.9,52.5],[-12.9,44]],['hot3_mid',[38.4,-16.0],[34.6,-18.0]],['hot3_stop',[34.6,-16],[34.6,-24]],['tower_top',[93,21],[94.4,23]],
];
(async()=>{const g=await K.open('?roam',{w:1280,h:720,wait:240000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});
 for(const [n,p,q] of V){const r=await g.run(([p,q])=>{T.up();const w=Math.atan2(-(q[0]-p[0]),q[1]-p[1]);nr.R.place(p[0],p[1],w);nr.R.read();nr.job.yaw=w;nr.job.pitch=0;nr.job.rig.reset();nr.view.fade=0;T.step(4);T.walk(q[0],q[1],{near:.06,n:200});T.rest(20);const c=nr.view.cam.position;return [p,'to',[nr.R.s.x,nr.R.s.y].map(a=>+a.toFixed(2)),'eye',[c.x,-c.z,c.y].map(a=>+a.toFixed(2))];},[p,q]);console.log(n,JSON.stringify(r));await g.pic(n);}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
