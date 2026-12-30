// foot tester: chosen views at 1280x720, on foot, without the screen's marks
const K=require('./repo/Web/tests/phase2/kit.js');
const V=[ // name, place, looks at
['cf_from_south',[102,-92],[109,-60]],['cf_from_west',[95,-86.6],[115,-78]],['cf_mid_w',[117,-86],[60,-78]],['cf_nw',[100.5,-70.5],[60,-79]],['cf_n',[117.6,-70],[109,0]],
['cu_n1',[-36.2,-87],[-27,-40]],['cu_n2',[-19.5,-87],[-27,-40]],['cu_road',[-26,-75],[-27,-40]],['cr_n1',[44.3,-87],[52,-40]],['cr_n2',[61,-87],[52,-40]],['cr_road',[54.5,-75],[52,-40]],
['chf_w',[117.6,50],[60,58]],['chf_s',[100.7,66.6],[109,0]],['chr_s',[44.3,66.6],[52,0]],['chr_w',[61,50],[0,58]],['cq_n',[-88,-87],[-96,-20]],
['walkway_street',[9.6,-9.5],[5.6,2]],['walkway_mid',[5.6,2.4],[5.6,14]],['alley_w',[8,13.4],[-28,14.4]],['alley_e',[-2,14.6],[40,14]],['yard',[19.8,20],[30,21]],['cut_s',[12.5,-28],[12.5,-45]],['cut_n',[12,-31],[6,0]],['court',[-55,1],[-56,30]],['square',[66,-19],[84,-26]],['lane_s',[12.5,-42],[60,-42]],['hide_yard',[-68,27],[-80,27]],['alley_n_union',[-22,36.6],[10,36.6]],['truck',[23.6,17.5],[23.6,25]]];
(async()=>{const g=await K.open('?roam',{w:1280,h:720,wait:180000});await g.run(()=>{const s=document.createElement('style');s.textContent='#hud,.banner,#cap,.toast{visibility:hidden!important}';document.head.append(s);});const only=process.argv.slice(2);
 for(const [n,p,q] of V){if(only.length&&!only.some(o=>n.startsWith(o)))continue;const r=await g.run(([p,q])=>{const w=Math.atan2(-(q[0]-p[0]),q[1]-p[1]);nr.R.place(p[0],p[1],w);nr.R.read();nr.job.yaw=w;nr.job.pitch=.04;nr.job.rig.reset();nr.view.fade=0;T.step(12);return [T.s.x,T.s.y];},[p,q]);await g.pic('v_'+n);console.log(n,r.map(v=>v.toFixed(1)).join(' '));}
 console.log('errors',JSON.stringify(await g.close()));})().catch(e=>{console.log('BROKE',e.message);process.exit(1)});
