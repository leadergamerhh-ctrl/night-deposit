# the town as nr_plan places it, at night, with its own lamps: pictures at eye height.  p3t4foot_view.py out_folder name:x,y,z:tx,ty,tz ...
import bpy,sys,os,json,math,numpy as np
from mathutils import Vector
sys.dont_write_bytecode=True
R='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/repo'; sys.path[:0]=[R+'/Content/Python']; import nr_plan as p
out=sys.argv[1]; views=sys.argv[2:]; M=p.made(); d=p.load(); mats=M['materials']; way=M.get('ways',{})
bpy.ops.wm.read_factory_settings(use_empty=True); s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=int(os.environ.get('SPP','24')); s.cycles.use_denoising=True; s.cycles.max_bounces=3; s.cycles.use_light_tree=True; s.render.threads_mode='FIXED'; s.render.threads=int(os.environ.get('TH','2')); s.render.resolution_x=int(os.environ.get('W','960')); s.render.resolution_y=int(os.environ.get('H','540')); s.view_settings.view_transform='AgX'; s.view_settings.look='AgX - Medium High Contrast'; s.view_settings.exposure=float(os.environ.get('EV','0'))
w=bpy.data.worlds.new('w'); s.world=w; w.use_nodes=True; b=w.node_tree.nodes['Background']; b.inputs[0].default_value=(.10,.16,.28,1); b.inputs[1].default_value=.10
ims={}
def tex(q):
    if q not in ims: ims[q]=bpy.data.images.load(q)
    return ims[q]
def mat(m):
    n=m.name.split('.')[0]; m.use_nodes=True; t=m.node_tree; t.nodes.clear(); B=t.nodes.new('ShaderNodeBsdfPrincipled'); o=t.nodes.new('ShaderNodeOutputMaterial'); t.links.new(B.outputs[0],o.inputs[0]); e=mats.get(n,{})
    if n.startswith('M_TwnWay'):
        sg=n.endswith(('Sign','Chalk')); c=t.nodes.new('ShaderNodeTexImage'); c.image=tex(R+'/Art/unreal/town/T_Way'+('Signs' if sg else 'Tone')+'_C.png'); g=t.nodes.new('ShaderNodeTexImage'); g.image=tex(R+'/Art/unreal/town/T_Way'+('Signs' if sg else 'Tone')+'_R.png'); g.image.colorspace_settings.name='Non-Color'
        if not sg: c.interpolation=g.interpolation='Closest'
        q=t.nodes.new('ShaderNodeMath'); q.operation='MULTIPLY'; t.links.new(g.outputs[0],q.inputs[0]); t.links.new(g.outputs[0],q.inputs[1]); k=t.nodes.new('ShaderNodeMath'); k.operation='MULTIPLY'; k.inputs[1].default_value=way.get('sign_glow' if sg else 'glow',1)*(0 if n.endswith('Chalk') else 1); t.links.new(q.outputs[0],k.inputs[0]); t.links.new(c.outputs[0],B.inputs['Base Color']); t.links.new(c.outputs[0],B.inputs['Emission Color']); t.links.new(k.outputs[0],B.inputs['Emission Strength'])
        if n.endswith('Chalk'): t.links.new(c.outputs[0],B.inputs['Alpha'])
        return
    c=e.get('color') or (.3,.3,.3); B.inputs['Base Color'].default_value=(*c[:3],1); B.inputs['Roughness'].default_value=e.get('roughness',.6); B.inputs['Metallic'].default_value=e.get('metallic',0)
    if e.get('texture'):
        i=t.nodes.new('ShaderNodeTexImage'); i.image=tex(R+'/Art/textures/T_%s_C.png'%e['texture']); x=t.nodes.new('ShaderNodeMixRGB'); x.blend_type='MULTIPLY'; x.inputs[0].default_value=1; x.inputs[2].default_value=(*c[:3],1); t.links.new(i.outputs[0],x.inputs[1]); t.links.new(x.outputs[0],B.inputs['Base Color'])
    if 'alpha' in e: B.inputs['Alpha'].default_value=max(.1,e['alpha'])
    if e.get('glow'): B.inputs['Emission Color'].default_value=(*c[:3],1); B.inputs['Emission Strength'].default_value=e['glow']
lib={}
def get(n):
    if n in lib: return lib[n]
    m=M['meshes'].get(n)
    if not m: lib[n]=None; print('MISSING',n); return
    old=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f"{R}/{m['folder']}/{n}.fbx"); col=bpy.data.collections.new(n)
    for o in [o for o in bpy.data.objects if o not in old]:
        if o.type=='MESH':
            for q in o.data.materials: q and mat(q)
            col.objects.link(o)
        for c in list(o.users_collection):
            if c is not col: c.objects.unlink(o)
    lib[n]=col; return col
def stand(n,x,y,z,yaw,sx=1,sy=1):
    c=get(n)
    if not c: return
    o=bpy.data.objects.new(n,None); o.instance_type='COLLECTION'; o.instance_collection=c; o.location=(x,y,z); o.rotation_euler=(0,0,math.radians(yaw)); o.scale=(sx,sy,1); s.collection.objects.link(o)
for t in p.town(d,M['meshes'])+p.signs(d,M): stand(t['n'],t['x'],t['y'],t['z'],t['yaw'],t['sx'],t['sy'])
for e in p.shop(): stand(e['n'],*[e[k] for k in 'xyz'],e['yaw'])
CN=['SM_Sedan_Body','SM_Sedan_Maroon','SM_Taxi_Body','SM_PoliceCar_Body','SM_DeliveryTruck_Body']
for c in d['cars']:
    m=c['n']; x,y=(c['at'] if 'at' in c else (c['x'],c['y'])); f=c.get('face'); yaw=math.degrees(math.atan2(f[1],f[0])) if f else c.get('yaw',0); n=m if isinstance(m,str) else CN[int(m)]; n=n if n in M['meshes'] else n+'_Body'; stand(n,x,y,-.13,yaw)
    for u,v in ((1.62,.805),(1.62,-.805),(-1.62,.805),(-1.62,-.805)) if 'Maroon' not in n and 'Truck' not in n else ():
        a=math.radians(yaw); stand('SM_Wheel_Sedan',x+u*math.cos(a)-v*math.sin(a),y+u*math.sin(a)+v*math.cos(a),.22,yaw+(180 if v<0 else 0))
for l in p.town_lights(d):
    q=bpy.data.lights.new('p','POINT'); q.color=l['color']; q.energy=l['cd']*float(os.environ.get('LAMP','9')); q.shadow_soft_size=.12; o=bpy.data.objects.new('p',q); o.location=(l['x'],l['y'],l['z']-.25 if l['kind']=='lamp' else l['z']); s.collection.objects.link(o)
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(cam); s.camera=cam; cam.data.sensor_fit='VERTICAL'; cam.data.angle=math.radians(float(os.environ.get('FOV','78'))); cam.data.clip_start=.03; cam.data.clip_end=1500
import time
bpy.ops.wm.save_as_mainfile(filepath='/tmp/claude-0/s/936695750120/scratchpad/p3t4foot/town.blend',compress=False); print('SAVED',len(bpy.data.objects),flush=True)
