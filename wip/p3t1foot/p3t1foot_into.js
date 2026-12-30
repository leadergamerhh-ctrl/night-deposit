// foot tester: walk with the keys into drawn things the rules leave open, pictures on the way
const K=require('./repo/Web/tests/phase2/kit.js');
const V=[['tower_far',[94.45,22.4],[94.45,24.0]],['tower_near',[94.45,22.4],[94.45,25.15]],['tower_in',[94.45,22.4],[94.45,27]],['tower_side',[97.4,25.5],[95.2,25.55]],['tower_side_in',[97.4,25.5],[94.5,25.55]],
['news_far',[26.4,-17.7],[24.8,-17.7]],['news_near',[26.4,-17.7],[24.05,-17.7]],['news_in',[26.4,-17.7],[23.45,-17.72]],['power_near',[116,2.5],[118.2,2.5]],['power_in',[116,2.5],[121,2.5]],['chair_in',[28.4,3.7],[22,3.7]]];
(async()=>{const g=await K.open('?roam',{w:1280,h:720,wait:240000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});
 for(const [n,p,q] of V){const r=await g.run(([p,q])=>{T.up();const w=Math.atan2(-(q[0]-p[0]),q[1]-p[1]);nr.R.place(p[0],p[1],w);nr.R.read();nr.job.yaw=w;nr.job.pitch=0;nr.job.rig.reset();nr.view.fade=0;T.step(4);T.walk(q[0],q[1],{near:.06,n:200});T.rest(20);const c=nr.view.cam.position;return [p,'to',[nr.R.s.x,nr.R.s.y].map(a=>+a.toFixed(2)),'eye',[c.x,-c.z,c.y].map(a=>+a.toFixed(2))];},[p,q]);console.log(n,JSON.stringify(r));await g.pic(n);}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
