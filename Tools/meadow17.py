"""Cluster of bent blades for near riverbanks. Coordinates in metres."""
import bpy,random,math
from mathutils import Vector as V
from pathlib import Path
bpy.ops.wm.read_factory_settings(use_empty=True)
rng=random.Random(114)
r=rng.uniform
verts=[];attrs=[];faces=[]
for group in range(25):
 x=r(-2.9,2.9);y=r(-2.5,2.5)
 h=r(.34,.88)
 for j in range(18):
  a=r(0,math.tau)
  d=V((math.cos(a),math.sin(a),0));side=V((-d.y,d.x,0))
  p=V((x+r(-.17,.17),y+r(-.17,.17),-.19))
  tip=h*r(.66,1.18)
  w=r(.023,.063)
  bend=d*r(.15,.56)
  idx=len(verts)
  verts.extend((p-w*side,p+w*side,p+.37*bend+V((0,0,tip*.81))+side*.67*w,p+.37*bend+V((0,0,tip*.81))-side*.67*w,p+bend+V((0,0,tip))))
  attrs.extend(((.2,.93),(.24,.95),(.52,.56),(.49,.57),(r(.7,1),.06)))
  faces.extend(((idx,idx+1,idx+2,idx+3),(idx+3,idx+2,idx+4)))
mesh=bpy.data.meshes.new("Meadow17");mesh.from_pydata(verts,[],faces);mesh.update()
uv=mesh.uv_layers.new(name='Leaf')
for a in mesh.loops:uv.data[a.index].uv=attrs[a.vertex_index]
bpy.context.collection.objects.link(bpy.data.objects.new("Meadow17",mesh))
base=Path(__file__).resolve().parents[1]/'Intermediate'/'Boughs'
base.mkdir(exist_ok=True,parents=True)
bpy.ops.export_scene.fbx(filepath=str(base/'Meadow17.fbx'),object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z',bake_anim=False)
