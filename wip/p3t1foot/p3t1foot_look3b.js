// foot tester: chosen views at 1280x720, on foot, without the screen's marks
const K=require('./repo/Web/tests/phase2/kit.js');
const V=[['h1',[85,66.4],[130,60]],['h2',[95,66.4],[130,59]],['h3',[100.9,49.8],[125,64]],['h4',[117.6,66.8],[60,58]],['h5',[117.4,40],[110,70]],['h6',[107.4,45],[109,70]],['h7',[117.4,66.6],[108,-10]],['h8',[108,58],[108,-10]],['h9',[108,58],[50,58]],['h10',[96,56.5],[109,58]],
['hotel1',[25.2,5.2],[25.2,3.2]],['hotel2',[28.6,1.2],[22,3]],['hotel3',[25.2,1.9],[30,4]],['tower1',[92.5,24.6],[94.5,25.6]],['tower2',[94.45,26.4],[94.45,24]],['news1',[23.4,-17],[22,-19]],['news2',[25.5,-16],[22,-19]],['fire1',[-16.4,-3.6],[-16.4,-1]],['fire2',[41.4,-16.6],[41.4,-19]]
];
(async()=>{const g=await K.open('?roam',{w:1280,h:720,wait:180000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});const only=process.argv.slice(2);
 for(const [n,p,q] of V){if(only.length&&!only.some(o=>n.startsWith(o)))continue;const r=await g.run(([p,q])=>{const w=Math.atan2(-(q[0]-p[0]),q[1]-p[1]);nr.R.place(p[0],p[1],w);nr.R.read();nr.job.yaw=w;nr.job.pitch=.04;nr.job.rig.reset();nr.view.fade=0;T.step(12);return [T.s.x,T.s.y];},[p,q]);await g.pic('v_'+n);console.log(n,r.map(v=>v.toFixed(1)).join(' '));}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
