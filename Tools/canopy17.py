"""Blender background export for alpine spruce, pine, alder and understory."""
import bpy,random,math
from mathutils import Vector as V
from pathlib import Path
base=Path(__file__).resolve().parents[1]/'Intermediate'/'Boughs'
base.mkdir(exist_ok=True,parents=True)
Z=V((0,0,1))
def radial(a):return V((math.cos(a),math.sin(a),0))
for idx,name in enumerate(('Spruce17','Pine17','Alder17','Scrub17')):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 rng=random.Random(676+idx)
 un=rng.uniform
 vs=[];uv=[];faces=[]
 def vert(p,tone):
  vs.append(tuple(p));uv.append((tone,.94-.89*max(0.,min(1.,p.z/H))))
  return len(vs)-1
 def stem(a,b,r,s,n=6):
  f=(b-a).normalized();d=f.orthogonal().normalized();u=f.cross(d)
  l=[];h=[]
  for j in range(n):
   t=math.tau*j/n;v=d*math.cos(t)+u*math.sin(t)
   l.append(vert(a+v*r,.02));h.append(vert(b+v*s,.045))
  for j in range(n):faces.append((l[j-1],l[j],h[j],h[j-1]))
  faces.extend((tuple(reversed(l)),tuple(h)))
 def tuft(a,b,r,tone,aspect,steps=5):
  f=(b-a).normalized();d=f.cross(Z)
  if d.length<.01:d=f.orthogonal()
  d.normalize();u=f.cross(d)
  start=vert(a,tone*.65);end=vert(b,min(.995,tone+.19))
  rim=[]
  for j in range(steps):
   t=math.tau*j/steps
   rim.append(vert(a.lerp(b,un(.32,.73))+(d*math.cos(t)+aspect*u*math.sin(t))*r*un(.7,1.23),max(.16,min(.96,tone+un(-.13,.13)))))
  for j in range(steps):faces.extend(((start,rim[j],rim[j-1]),(end,rim[j-1],rim[j])))
 H=[20.,17.,9.3,3.2][idx]
 if idx<2:
  offset=radial(un(0,6))*.031
  def core(t):return t*Z+offset*t*(t/H)
  for j in range(10):
   stem(core(H*j/10 if j else -1.3),core(H*(j+1)/10),.29-.026*j,.264-.026*j,9)
  for j in range(27):
   h=H*(.13+.031*j if not idx else .322+.024*j)
   t=h/H
   radius=(4.15*(1-t)**.83 if not idx else 3.75*math.sin((t-.29)*4.12)**.66)
   for k in range(rng.randint(5,8)):
    angle=j*2.4+k*.96+un(-.21,.21)
    p=core(h+un(-.36,.38));d=radial(angle)
    s=radius*un(.64,1.23)
    drop=un(-.43,.06)*s+(.065 if not idx else .26)
    mid=p+.56*s*d+Z*drop
    stem(p,mid,.024+.016*s,.02,5)
    tone=un(.29,.62)+.13*t
    tuft(p,mid+.37*s*d+Z*.23,.175*s,tone,.82)
    for sign in [-1,1]:
     for n in range(5):
      q=p.lerp(mid,.19+.31*n)
      reach=s*(.57-.068*n)*un(.83,1.15)
      tip=q+reach*radial(angle+sign*un(.41,1.22))+Z*(un(-.46,.28)*reach+.18)
      tuft(q,tip,.263*reach,tone+un(-.057,.16),1.)
      if n<4:
       twig=q.lerp(tip,.54)
       tuft(twig,tip+radial(angle+sign*1.42)*.37*reach-Z*un(-.085,.43)*reach,.139*reach,tone+.15,.91,4)
  tuft(core(H-.9),core(H+.44),.32,.76,.91)
 else:
  for j in range(4 if idx==2 else 11):
   root=radial(j*2.4)*un(0,.32 if idx==2 else 1.65)-Z*.66
   top=root+radial(j*2.4)*un(.5,1.43)+Z*(H*un(.66,.96))
   stem(root,top,.125 if idx==2 else .045,.016)
   for k in range(13 if idx==2 else 5):
    p=root.lerp(top,un(.48,.96))
    head=p+radial(k*2.39+j)*un(.57,1.78)*(1 if idx==2 else .53)+Z*H*.14
    stem(p,head,.036,.007,5)
    r=.81 if idx==2 else .414
    for t in range(12):
     tip=head+r*(un(.15,1.48)*radial(t*2.43)+un(-.42,1.18)*Z)
     tuft(head-Z*.34*r,tip,r*un(.31,.76),un(.32,.81),.82,7)
 mesh=bpy.data.meshes.new(name);mesh.from_pydata(vs,[],faces);mesh.update()
 layer=mesh.uv_layers.new(name='Shoot')
 for l in mesh.loops:layer.data[l.index].uv=uv[l.vertex_index]
 for poly in mesh.polygons:poly.use_smooth=True
 tree=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(tree)
 bpy.ops.export_scene.fbx(filepath=str(base/(name+'.fbx')),object_types={'MESH'},mesh_smooth_type='FACE',axis_forward='-Y',axis_up='Z',bake_anim=False)
 print('CROWN17',name,len(faces),tuple(tree.dimensions))
