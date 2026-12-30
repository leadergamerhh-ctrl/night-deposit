// foot tester: every crossing, four ways, as somebody on foot sees it. node p3t1foot_cross.js [W H]
const K=require('./repo/Web/tests/phase2/kit.js'),fs=require('fs'),path=require('path');
const J=[['cannery_quay',-96.16,-78.54],['cannery_union',-27.72,-78.54],['cannery_railway',52.72,-78.54],['cannery_foundry',109.16,-78.54],['canal_quay',-96.16,-10.1],['canal_union',-27.72,-10.1],['canal_railway',52.72,-10.1],['canal_foundry',109.16,-10.1],['chandler_quay',-96.16,58.34],['chandler_union',-27.72,58.34],['chandler_railway',52.72,58.34],['chandler_foundry',109.16,58.34]];
const D={E:[1,0],W:[-1,0],N:[0,1],S:[0,-1]};
(async()=>{const g=await K.open('?roam',{w:960,h:540,wait:180000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});
 const out=[];for(const [n,x,y] of J)for(const [k,[a,b]] of Object.entries(D)){ // stands on the near right corner of the way he looks
  const px=x-a*8.7+b*8.3,py=y-b*8.7-a*8.3;const r=await g.run(([px,py,a,b])=>{nr.R.place(px,py,Math.atan2(-a,b));nr.R.read();nr.job.yaw=Math.atan2(-a,b)+.06;nr.job.pitch=.06;nr.job.rig.reset();nr.view.fade=0;T.step(12);return [T.s.x,T.s.y,T.d.in];},[px,py,a,b]);
  await g.pic(`x_${n}_${k}`);out.push([n,k,...r]);console.log(n,k,r.map(v=>typeof v==='number'?v.toFixed(1):v).join(' '));}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
