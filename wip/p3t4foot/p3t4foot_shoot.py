import bpy,sys,os,math,time
from mathutils import Vector
out=sys.argv[1]; bpy.ops.wm.open_mainfile(filepath='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/town.blend'); s=bpy.context.scene; cam=s.camera; s.cycles.samples=int(os.environ.get('SPP','20')); s.render.resolution_x=int(os.environ.get('W','960')); s.render.resolution_y=int(os.environ.get('H','540')); s.render.threads=int(os.environ.get('TH','3')); s.view_settings.exposure=float(os.environ.get('EV','0')); s.render.use_persistent_data=True; cam.data.angle=math.radians(float(os.environ.get('FOV','54')))
os.makedirs(out,exist_ok=True); L=[o for o in bpy.data.objects if o.type=='LIGHT']
for v in sys.argv[2:]:
    n,a,b=v.split(':'); a,b=[Vector(map(float,q.split(','))) for q in (a,b)]; f=(b-a).normalized(); near=sorted(L,key=lambda o:(o.location-a-f*18).length)[:70]
    for o in L: o.hide_render=o not in near
    cam.location=a; cam.rotation_euler=(b-a).to_track_quat('-Z','Y').to_euler(); s.render.filepath=f'{out}/{n}.png'; t=time.time(); bpy.ops.render.render(write_still=True); print('SHOT',n,round(time.time()-t),flush=True)
