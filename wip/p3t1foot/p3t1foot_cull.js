// foot tester: the same view with and without the list of visible models
const K=require('./repo/Web/tests/phase2/kit.js'),fs=require('fs'),S=JSON.parse(fs.readFileSync(__dirname+'/shots/p3/sight.json'));
const V=[...S.cull.filter(v=>v[2]===1.62).slice(0,4).map((v,i)=>['cull'+i,v]),...S.hole.filter(v=>v[2]===1.62).slice(0,3).map((v,i)=>['hole'+i,v])];
(async()=>{const g=await K.open('?roam',{w:1280,h:720,wait:240000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});
 for(const [n,v] of V)for(const c of [true,false]){const r=await g.run(([v,c])=>{const w=v[3];nr.R.place(v[0],v[1],w);nr.R.read();nr.job.yaw=w;nr.job.pitch=-.16;nr.job.rig.reset();nr.view.fade=0;nr.street.d.cull=c;T.see=true;T.step(3);return [nr.R.s.x,nr.R.s.y,nr.street.d.cull];},[v,c]);console.log(n,c,JSON.stringify(v),JSON.stringify(r));await g.pic(n+(c?'_list':'_all'));}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
