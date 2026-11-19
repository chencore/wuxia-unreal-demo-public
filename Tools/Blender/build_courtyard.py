"""Original modular wuxia courtyard. Blender 5.2+, headless, no downloaded content.
Run: Blender -b --factory-startup --python Tools/Blender/build_courtyard.py
Coordinates are meters in Blender and centimeters in courtyard.json.
"""
import bpy, bmesh, math, json, random, sys
from pathlib import Path
from mathutils import Vector, Matrix

ROOT = Path(__file__).resolve().parents[2]
EXPORT = ROOT / 'ArtSource/Exports'
PREVIEW = ROOT / 'Docs/Preview'
for p in (EXPORT, PREVIEW, ROOT / 'Content/Data'): p.mkdir(parents=True, exist_ok=True)
random.seed(79)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc = bpy.context.scene
sc.unit_settings.system = 'METRIC'
sc.unit_settings.scale_length = 1.0
sc.unit_settings.length_unit = 'METERS'
kit = bpy.data.collections.new('ASSET_OriginalCourtyardKit'); sc.collection.children.link(kit)
layout = bpy.data.collections.new('Courtyard_Layout'); sc.collection.children.link(layout)
studio = bpy.data.collections.new('Preview_Studio'); sc.collection.children.link(studio)
palette = {
 'M_Stone':([.31,.37,.35,1],.86,0),
 'M_Wood':([.13,.055,.035,1],.7,0),
 'M_Roof':([.025,.13,.14,1],.48,0),
 'M_Bamboo':([.13,.27,.09,1],.65,0),
 'M_Leaf':([.07,.22,.12,1],.8,0),
 'M_Red':([.52,.035,.025,1],.43,0),
 'M_Gold':([.75,.43,.12,1],.33,1),
 'M_Jade':([.18,.44,.36,1],.28,0),
 'M_Metal':([.55,.65,.66,1],.28,1),
 'M_Plaster':([.68,.64,.49,1],.94,0),
 'M_StoneLight':([.45,.48,.41,1],.87,0),
}
mats = {}
for name,(col,rough,metal) in palette.items():
 m=bpy.data.materials.new(name); m.diffuse_color=col
 bs=next(n for n in m.node_tree.nodes if n.type=='BSDF_PRINCIPLED')
 bs.inputs['Base Color'].default_value=col; bs.inputs['Roughness'].default_value=rough; bs.inputs['Metallic'].default_value=metal
 mats[name]=m

class Mesh:
 def __init__(self): self.v=[];self.f=[];self.mi=[]
 def add(self,v,f,mat='M_Stone',matrix=None):
  start=len(self.v); self.v += [tuple(matrix@Vector(p)) if matrix else tuple(p) for p in v]
  self.f += [tuple(start+i for i in q) for q in f]; self.mi += [list(mats).index(mat)]*len(f)
 def box(self,c,d,mat='M_Stone',rz=0):
  x,y,z=[a/2 for a in d]
  vs=[(-x,-y,-z),(-x,-y,z),(-x,y,-z),(-x,y,z),(x,-y,-z),(x,-y,z),(x,y,-z),(x,y,z)]
  self.add(vs,[(0,4,6,2),(1,3,7,5),(0,1,5,4),(2,6,7,3),(0,2,3,1),(4,5,7,6)],mat,Matrix.Translation(c)@Matrix.Rotation(rz,4,'Z'))
 def cyl(self,c,r,h,mat='M_Stone',n=12,r2=None):
  r2=r if r2 is None else r2
  vs=[(c[0]+rr*math.cos(i*math.tau/n),c[1]+rr*math.sin(i*math.tau/n),c[2]+zz) for zz,rr in [(-h/2,r),(h/2,r2)] for i in range(n)]
  vs += [(c[0],c[1],c[2]-h/2),(c[0],c[1],c[2]+h/2)]
  fs=[]
  for i in range(n):
   j=(i+1)%n;fs += [(i,j,j+n,i+n),(2*n,j,i),(2*n+1,i+n,j+n)]
  self.add(vs,fs,mat)
 def beam(self,a,b,r,mat='M_Wood',n=10):
  a,b=Vector(a),Vector(b); direction=b-a
  tmp=Mesh();tmp.cyl((0,0,0),r,direction.length,mat,n)
  self.add(tmp.v,tmp.f,mat,Matrix.Translation((a+b)/2)@direction.to_track_quat('Z','Y').to_matrix().to_4x4())
 def ellipsoid(self,c,d,mat='M_Red',segments=16,rings=8):
  # Closed latitude rings without coincident pole vertices.
  vs=[(c[0],c[1],c[2]+d[2])]
  for j in range(1,rings):
   t=math.pi*j/rings
   for i in range(segments):
    u=math.tau*i/segments;vs.append((c[0]+d[0]*math.sin(t)*math.cos(u),c[1]+d[1]*math.sin(t)*math.sin(u),c[2]+d[2]*math.cos(t)))
  bottom=len(vs);vs.append((c[0],c[1],c[2]-d[2]));fs=[]
  for i in range(segments):fs.append((0,1+i,1+(i+1)%segments))
  for j in range(rings-2):
   for i in range(segments):
    a=1+j*segments+i;b=1+j*segments+(i+1)%segments;fs.append((a,a+segments,b+segments,b))
  for i in range(segments):fs.append((bottom,1+(rings-2)*segments+(i+1)%segments,1+(rings-2)*segments+i))
  self.add(vs,fs,mat)
 def roof(self,width,depth,z):
  # Closed curved tiled gable: rise at ridge, then sweep upward at the eaves.
  half=depth/2; rows=8; cols=max(8,round(width/.25))
  for side in (-1,1):
   for i in range(cols):
    x0=-width/2+i*width/cols+.012;x1=x0+width/cols-.024
    for j in range(rows):
     a=j/rows;b=(j+1)/rows
     def pos(x,t,dz=0): return (x,side*half*t,z+1.15*(1-t)**2+.31*t**6+dz)
     self.add([pos(x0,a),pos(x1,a),pos(x1,b),pos(x0,b),pos(x0,a,-.09),pos(x1,a,-.09),pos(x1,b,-.09),pos(x0,b,-.09)],[(0,1,2,3),(4,7,6,5),(0,4,5,1),(1,5,6,2),(2,6,7,3),(3,7,4,0)],'M_Roof')
  self.beam((-width/2-.2,0,z+1.18),(width/2+.2,0,z+1.18),.095,'M_Gold',12)
  for x in (-width/2,width/2):
   for side in (-1,1):
    start=.22 if depth<1 else 0
    ps=[(x,side*half*t,z+1.15*(1-t)**2+.31*t**6+.04) for t in [start+(1-start)*j/8 for j in range(9)]]
    for a,b in zip(ps,ps[1:]):self.beam(a,b,.06,'M_Gold',8)
 def finish(self,name,bevel=.018):
  me=bpy.data.meshes.new(name+'_Mesh');me.from_pydata(self.v,[],self.f);me.update()
  ob=bpy.data.objects.new(name,me);kit.objects.link(ob)
  for m in mats.values():me.materials.append(m)
  for p,mi in zip(me.polygons,self.mi):p.material_index=mi
  bm=bmesh.new();bm.from_mesh(me);bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(me);bm.free()
  bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
  if bevel:
   md=ob.modifiers.new('Soft handcrafted edges','BEVEL');md.width=bevel;md.segments=2;md.limit_method='ANGLE'
   bpy.ops.object.modifier_apply(modifier=md.name)
  # A deterministic unique UV triangle grid: solid-color kit, no external textures.
  bm=bmesh.new();bm.from_mesh(me)
  # Bevel miters on small gold ribs may emit zero-length corner edges.
  # Weld only within each original connected shell. Separate masonry and roof
  # pieces often touch and must keep their own closed topology.
  remaining=set(bm.verts)
  while remaining:
   seed=remaining.pop();group={seed};todo=[seed]
   while todo:
    for e in todo.pop().link_edges:
     for v in e.verts:
      if v in remaining:remaining.remove(v);group.add(v);todo.append(v)
   bmesh.ops.remove_doubles(bm,verts=list(group),dist=1e-6)
  bmesh.ops.dissolve_degenerate(bm,edges=bm.edges[:],dist=1e-6)
  bmesh.ops.triangulate(bm,faces=bm.faces)
  tiny=[f for f in bm.faces if f.calc_area()<1e-10]
  if tiny:bmesh.ops.delete(bm,geom=tiny,context='FACES_ONLY')
  loose=[e for e in bm.edges if not e.link_faces]
  if loose:bmesh.ops.delete(bm,geom=loose,context='EDGES')
  bmesh.ops.recalc_face_normals(bm,faces=bm.faces);bm.to_mesh(me);bm.free()
  uv=me.uv_layers.new(name='UV0');grid=math.ceil(math.sqrt(len(me.polygons)));step=1/grid
  for i,p in enumerate(me.polygons):
   x=(i%grid)*step;y=(i//grid)*step
   for li,co in zip(p.loop_indices,[(.1,.1),(.9,.1),(.1,.9)]):uv.data[li].uv=(x+co[0]*step,y+co[1]*step)
  ob.asset_mark();ob.asset_data.author='Original procedural artwork';ob.asset_data.description='Wuxia courtyard modular game asset; meters; bottom-centered origin.'
  return ob

assets={}
def save(m,n,b=.018): assets[n]=m.finish(n,b);return assets[n]

# 8m paving module: tops at Z=0, narrow intentional grout reveals.
m=Mesh()
m.box((0,0,-.23),(8,8,.04),'M_Stone')
for x in range(8):
 for y in range(8):m.box((-3.5+x,-3.5+y,-.115),(.978,.978,.23),'M_StoneLight' if (x*3+y)%7==0 else 'M_Stone')
save(m,'SM_StoneTile',.012)

# Circular eight-trigram inspired geometric training court.
m=Mesh()
m.cyl((0,0,.022),3.8,.044,'M_StoneLight',64)
m.cyl((0,0,.054),3.45,.024,'M_Stone',64)
for i in range(8):
 a=i*math.tau/8
 m.box((3.15*math.cos(a),3.15*math.sin(a),.078),(.5,.07,.022),'M_Jade',a)
 for j in range(3):m.box(((2.55+j*.14)*math.cos(a),(2.55+j*.14)*math.sin(a),.078),(.06,.12,.022),'M_Gold',a)
m.cyl((0,0,.079),.36,.028,'M_Jade',32)
save(m,'SM_CourtMedallion',.005)

# Four-meter plaster-and-stone wall with protective ceramic tile cap.
m=Mesh();m.box((0,0,.3),(4,.65,.6));m.box((0,0,1.65),(3.97,.38,2.5),'M_Plaster')
m.box((0,-.215,.8),(4,.08,.15),'M_StoneLight');m.box((0,.215,.8),(4,.08,.15),'M_StoneLight')
for x in [-1.5,-.5,.5,1.5]:m.box((x,0,.3),(.018,.668,.48),'M_StoneLight')
m.roof(4.06,.94,2.8);save(m,'SM_CourtyardWall',.014)

m=Mesh();m.box((0,0,.2),(.9,.9,.4));m.box((0,0,1.7),(.57,.57,2.7),'M_StoneLight');m.box((0,0,3.12),(.83,.83,.21));m.cyl((0,0,3.38),.39,.32,'M_Roof',4,r2=.09);save(m,'SM_WallPost')

# Ceremonial gate: an 8m open passage with double lintels and a gilded plaque.
m=Mesh()
for x in (-3.1,3.1):
 m.box((x,0,.2),(.95,.95,.4));m.cyl((x,0,2.15),.24,3.9,'M_Red',16)
 m.cyl((x,0,.48),.29,.17,'M_Gold',16);m.cyl((x,0,3.88),.31,.18,'M_Gold',16)
 for side in (-1,1):m.beam((x,0,3.1),(x-math.copysign(.85,x),side*.65,4.0),.11)
m.box((0,0,4.04),(7.2,.44,.4),'M_Red');m.box((0,0,4.36),(7.3,.45,.25),'M_Wood')
m.box((0,-.31,3.87),(1.88,.13,.62),'M_Gold');m.box((0,-.395,3.87),(1.7,.07,.48),'M_Roof')
# Three original seal-like gold forms, rather than illegible generated calligraphy.
for x in (-.5,0,.5):
 m.box((x,-.45,3.87),(.05,.07,.27),'M_Gold');m.box((x,-.435,3.98),(.23,.07,.04),'M_Gold');m.box((x,-.435,3.77),(.23,.07,.04),'M_Gold')
m.roof(8.2,3.2,4.52);save(m,'SM_MountainGate',.014)

# Elevated six-post open pavilion, wide eaves and railings.
m=Mesh();m.box((0,0,.18),(6.4,5.4,.36));m.box((0,0,.42),(6.05,5.05,.2),'M_StoneLight')
for x in (-2.5,0,2.5):
 for y in (-2,2):
  m.cyl((x,y,.65),.29,.29);m.cyl((x,y,2.3),.17,3.3,'M_Red',12);m.cyl((x,y,3.87),.23,.19,'M_Gold',12)
for y in (-2,2):m.box((0,y,3.95),(5.7,.3,.3),'M_Wood')
for x in (-2.5,2.5):
 m.box((x,0,3.91),(.26,4.22,.25),'M_Wood');m.box((x,0,1.25),(.12,4,.12),'M_Red')
 for y in (-1.6,-.8,0,.8,1.6):m.box((x,y,.93),(.1,.1,.68),'M_Wood')
m.box((0,2,1.25),(5,.12,.12),'M_Red')
for x in (-2,-1,0,1,2):m.box((x,2,.93),(.1,.1,.68),'M_Wood')
m.roof(7.3,6.2,4.14);save(m,'SM_JadePavilion',.018)

m=Mesh()
for dz,w in [(.09,3.4),(.27,2.95),(.45,2.5)]:m.box((0,(dz-.3)*1.7,dz),(w,1.4,.18),'M_StoneLight')
save(m,'SM_StoneSteps',.018)

# Low-poly closed bamboo leaves, with no alpha texture or two-sided dependency.
m=Mesh()
for k in range(8):
 a0=k*math.tau/8;rad=.6 if k%2 else .9
 x=rad*math.cos(a0);y=rad*math.sin(a0);h=random.uniform(3,5.4)
 a=(x,y,0);b=(x+random.uniform(-.3,.3),y+random.uniform(-.2,.2),h)
 m.beam(a,b,.065,'M_Bamboo',8)
 for j in range(1,int(h/.45)):
  t=(j*.45+k*.017)/h;p=Vector(a).lerp(Vector(b),t);m.cyl(p,.078,.055,'M_Jade',8)
 for j in range(5):
  z=h*(.54+.09*j);ang=random.uniform(0,math.tau);base=(x,y,z);tip=(x+math.cos(ang)*.85,y+math.sin(ang)*.85,z+.15)
  m.beam(base,tip,.022,'M_Bamboo',6)
  for side in (-1,1):
   for t in (.35,.62,.88):
    q=Vector(base).lerp(Vector(tip),t);d=Vector((math.cos(ang+side*.75),math.sin(ang+side*.75),.15))*.52
    end=q+d;mid=q+d*.5;across=Vector((-d.y,d.x,.04)).normalized()*.09
    m.add([q,mid+across,end,mid-across,mid+Vector((0,0,.026))],[(0,1,4),(1,2,4),(2,3,4),(3,0,4),(0,3,2,1)],'M_Leaf')
save(m,'SM_BambooCluster',.003)

# Lantern is mounted on a tall red timber post, complete with tassel.
m=Mesh();m.box((0,0,.13),(.62,.62,.26));m.cyl((0,0,1.62),.065,2.98,'M_Wood',10)
m.beam((0,0,3.05),(.65,0,3.05),.055,'M_Wood',10);m.beam((.58,0,3.05),(.58,0,2.76),.018,'M_Gold',8)
m.ellipsoid((.58,0,2.38),(.33,.33,.43),'M_Red')
for z in (2.01,2.74):m.cyl((.58,0,z),.24,.09,'M_Gold',16)
for i in range(8):
 a=i*math.tau/8
 for j in range(6):
  t0=.25+(math.pi-.5)*j/6;t1=.25+(math.pi-.5)*(j+1)/6
  pts=[(.58+.337*math.sin(t)*math.cos(a),.337*math.sin(t)*math.sin(a),2.38+.43*math.cos(t)) for t in (t0,t1)]
  m.beam(*pts,.012,'M_Gold',6)
m.cyl((.58,0,1.83),.035,.32,'M_Gold',8);m.cyl((.58,0,1.65),.065,.18,'M_Red',10,r2=.02)
save(m,'SM_RedLantern',.006)

m=Mesh()
for c,d in [((0,0,.75),(1.2,.88,.75)),((.7,.3,.35),(.7,.65,.35)),((-.6,.45,.3),(.6,.5,.3))]:
 # Deliberately faceted scholarly stones, closed and ground aligned.
 m.ellipsoid(c,d,'M_Stone',7,4)
save(m,'SM_ScholarsRock',0)

m=Mesh();m.box((0,0,.14),(1.9,1.2,.28));m.box((0,0,.38),(1.6,.95,.2),'M_StoneLight');m.box((0,0,1.35),(1.12,.46,1.78),'M_Jade');m.box((0,0,2.29),(1.35,.68,.18),'M_StoneLight')
for z in (.95,1.25,1.55,1.85):
 m.box((0,-.242,z),(.28,.025,.035),'M_Gold');m.box((.1,-.243,z+.055),(.035,.025,.13),'M_Gold')
save(m,'SM_AncientStele',.035)

m=Mesh();m.cyl((0,0,.08),.48,.16,'M_Stone',16);m.cyl((0,0,.85),.15,1.54,'M_Wood',12)
m.cyl((0,0,1.35),.29,.69,'M_Bamboo',12);m.ellipsoid((0,0,1.91),(.23,.23,.23),'M_Wood',12,6)
m.beam((-.7,0,1.52),(.7,0,1.52),.09,'M_Wood',10);m.beam((0,0,1.08),(.5,-.4,.82),.075,'M_Wood',10)
for z in (1.1,1.2,1.3,1.4,1.5,1.6):m.cyl((0,0,z),.297,.028,'M_Gold',12)
save(m,'SM_TrainingDummy',.012)

m=Mesh();m.box((0,0,.25),(.09,.055,.5),'M_Wood');m.ellipsoid((0,0,.045),(.08,.045,.045),'M_Jade',10,4);m.box((0,0,.52),(.39,.07,.06),'M_Gold')
m.add([(-.065,-.022,.55),(.065,-.022,.55),(-.065,.022,.55),(.065,.022,.55),(-.055,-.018,1.32),(.055,-.018,1.32),(-.055,.018,1.32),(.055,.018,1.32),(0,0,1.5)],[(0,1,5,4),(2,6,7,3),(0,4,6,2),(1,3,7,5),(4,5,8),(5,7,8),(7,6,8),(6,4,8),(0,2,3,1)],'M_Metal')
save(m,'SM_JadeSword',.005)

m=Mesh();m.box((0,0,.14),(2.5,1.8,.28));m.box((0,0,.37),(2.25,1.55,.24),'M_StoneLight');m.box((0,0,.51),(2.1,1.4,.08),'M_Wood')
for x in (-1.1,1.1):m.box((x,0,.62),(.16,1.7,.35),'M_Jade')
for y in (-.77,.77):m.box((0,y,.62),(2.1,.16,.35),'M_Jade')
save(m,'SM_JadePlanter',.025)

placements=[]
def place(name,x,y,z=0,yaw=0,scale=(1,1,1),manifest=True):
 ob=assets[name].copy();ob.data=assets[name].data;ob.name='ENV_'+name[3:];layout.objects.link(ob);ob.location=(x,y,z);ob.rotation_euler.z=math.radians(yaw);ob.scale=scale
 if manifest:placements.append(dict(asset=name,location=[round(x*100,3),round(y*100,3),round(z*100,3)],rotation=[0,yaw,0],scale=list(scale)))
 return ob
for x in (-12,-4,4,12):
 for y in (-12,-4,4,12):place('SM_StoneTile',x,y)
place('SM_CourtMedallion',0,0)
for x in (-14,-10,-6,-2,2,6,10,14):
 place('SM_CourtyardWall',x,15.6)
 if abs(x)>4:place('SM_CourtyardWall',x,-15.6)
for y in (-14,-10,-6,-2,2,6,10,14):
 for x in (-15.6,15.6):place('SM_CourtyardWall',x,y,yaw=90)
for x in (-15.6,15.6):
 for y in (-15.6,-7.8,0,7.8,15.6):place('SM_WallPost',x,y)
place('SM_MountainGate',0,-15.4)
place('SM_JadePavilion',-9.2,10.8)
place('SM_StoneSteps',-9.2,7.65)
for x,y,s in [(13,12,1),(-13,13,.9),(13,-12,.85),(-13,-11,1.05),(12,5,.95),(-13,4,.8),(7,13,.9),(13,-4,.8)]:
 place('SM_BambooCluster',x,y,scale=(s,s,s))
for x,y in [(-3.2,-13.6),(3.2,-13.6),(-6,6.4),(-12.5,6.4),(6.2,10.8),(10.8,-9.8),(-11,-7.8),(11,0)]:place('SM_RedLantern',x,y,yaw=90 if x>0 else -90)
for x,y,s,yaw in [(12,11,1,35),(-12.5,12.2,1.2,20),(11.8,-11,.8,100),(-12.5,-9,.9,20),(11,4,.65,0)]:place('SM_ScholarsRock',x,y,yaw=yaw,scale=(s,s,s))
for x,y in [(-12.5,-4),(12.5,-5),(-5,12.8),(5,12.8)]:place('SM_JadePlanter',x,y)
# These two props are shown in the Blender preview but spawned by interactive UE actors.
place('SM_AncientStele',0,9,manifest=False)
place('SM_TrainingDummy',4,4.5,manifest=False)

manifest=dict(version=1,assets=[dict(name=n,fbx=f'ArtSource/Exports/{n}.fbx',collision=n not in ('SM_BambooCluster','SM_RedLantern','SM_JadeSword')) for n in assets],placements=placements)
manifest['materials']={n:dict(base_color=c,roughness=r,metallic=mt) for n,(c,r,mt) in palette.items()}
(ROOT/'Content/Data/courtyard.json').write_text(json.dumps(manifest,indent=2))

# Source meshes remain at origin in hidden source collection; every FBX uses one mesh.
export_results=[]
for n,ob in assets.items():
 bpy.ops.object.select_all(action='DESELECT');ob.select_set(True);bpy.context.view_layer.objects.active=ob
 path=EXPORT/(n+'.fbx')
 status=bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,object_types={'MESH'},use_mesh_modifiers=True,mesh_smooth_type='FACE',use_triangles=True,use_tspace=True,bake_anim=False,add_leaf_bones=False,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Z',axis_up='Y')
 export_results.append(dict(ok=status=={'FINISHED'} and path.stat().st_size>0,preset='unreal_static',file=str(path),bytes=path.stat().st_size))
kit.hide_render=True;kit.hide_viewport=True

# Preview studio: quiet warm afternoon, teal roofs and vermilion architectural accents.
world=bpy.data.worlds.new('Warm_Haze');sc.world=world;world.use_nodes=True
world.node_tree.nodes.get('Background').inputs[0].default_value=(.30,.40,.43,1);world.node_tree.nodes.get('Background').inputs[1].default_value=.45
def light(name,typ,loc,power,color,size=10):
 d=bpy.data.lights.new(name,typ);d.energy=power;d.color=color
 if typ=='AREA':d.shape='DISK';d.size=size
 ob=bpy.data.objects.new(name,d);studio.objects.link(ob);ob.location=loc;ob.rotation_euler=(Vector((0,0,0))-ob.location).to_track_quat('-Z','Y').to_euler();return ob
sun=light('Sun_LateAfternoon','SUN',(-10,-8,14),2.1,(1,.79,.54));sun.data.angle=.12
light('Sky_Fill','AREA',(2,-2,20),2400,(.55,.75,1),22)
# Neutral backdrop below the courtyard perimeter.
m=Mesh();m.box((0,0,-.49),(200,200,.5),'M_Plaster');bg=m.finish('Preview_Backdrop',0)
for c in list(bg.users_collection):c.objects.unlink(bg)
studio.objects.link(bg)
def camera(name,loc,target,ortho):
 d=bpy.data.cameras.new(name);d.type='ORTHO';d.ortho_scale=ortho
 ob=bpy.data.objects.new(name,d);studio.objects.link(ob);ob.location=loc;ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler();return ob
sc.camera=camera('Camera_CourtyardOverview',(31,-39,33),(0,0,1.2),46)
sc.render.engine='CYCLES';sc.cycles.samples=40;sc.cycles.use_denoising=True
sc.cycles.adaptive_threshold=.06;sc.cycles.max_bounces=6
sc.render.resolution_x=1600;sc.render.resolution_y=1200;sc.render.resolution_percentage=100
sc.render.image_settings.file_format='PNG';sc.render.filepath=str(PREVIEW/'courtyard-overview.png')
sc.view_settings.view_transform='AgX'
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'ArtSource/WuxiaCourtyard.blend'))
report=dict(blender=bpy.app.version_string,source='ArtSource/WuxiaCourtyard.blend',original_art=True,asset_count=len(assets),placement_count=len(placements),material_count=len(mats),assets={n:dict(vertices=len(o.data.vertices),triangles=len(o.data.polygons),dimensions_m=[round(x,4) for x in o.dimensions],materials=sorted({o.data.materials[p.material_index].name for p in o.data.polygons})) for n,o in assets.items()},materials=manifest['materials'],exports=export_results,verification={'unreal_import':'Not run: no Unreal editor claim.'},preview_only_interactive_props=['SM_AncientStele','SM_TrainingDummy'],notes=['Paving module top is Z=0; its foundation bottom is intentionally -0.25m.','Disconnected tiles, foliage leaves, roof tiles, metal filigree and mortar reveals are intentional modular construction.','Solid shared-color PBR materials, unique triangle UV0, no external textures.','Unreal generates lightmap UV and collision during import.'])
(ROOT/'Docs/asset-report.json').write_text(json.dumps(report,indent=2))
bpy.ops.render.render(write_still=True)
print('COURTYARD_BUILT',len(assets),len(placements))
