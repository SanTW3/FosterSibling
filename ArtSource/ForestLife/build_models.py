import bpy, math, random
from pathlib import Path
from mathutils import Vector
OUT=Path('C:/Rendevouz/ForestLife');random.seed(624)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
def material(n,c):
 m=bpy.data.materials.new(n);m.diffuse_color=(*c,1);return m
bark=material('M_LifeBark',(.19,.13,.08));birch=material('M_LifeBirch',(.58,.58,.49));leaves=material('M_LifeLeaves',(.12,.23,.045));moss=material('M_LifeMoss',(.12,.24,.035));grass=material('M_LifeGrass',(.15,.26,.045));rockmat=material('M_LifeRock',(.28,.30,.24));parts=[]
def add(o,m):
 o.data.materials.clear();o.data.materials.append(m);parts.append(o);return o
def tube(a,b,r1,r2,m=bark):
 a,b=Vector(a),Vector(b);bpy.ops.mesh.primitive_cone_add(vertices=10,radius1=r1,radius2=r2,depth=(b-a).length,location=(a+b)/2);o=bpy.context.object;o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler()
 for p in o.data.polygons:p.use_smooth=len(p.vertices)==4
 return add(o,m)
def lump(p,scale,m=moss):
 bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=1,radius=1,location=p);o=bpy.context.object;o.scale=scale
 for v in o.data.vertices:v.co*=random.uniform(.85,1.14)
 for f in o.data.polygons:f.use_smooth=True
 return add(o,m)
def export(name):
 bpy.ops.object.select_all(action='DESELECT')
 for o in parts:o.select_set(True)
 bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();o=bpy.context.object;o.name=name;bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 # Vertex red is the wind mask; solid stems and moss stay anchored.
 col=o.data.color_attributes.new(name='WindWeight',type='BYTE_COLOR',domain='CORNER')
 for p in o.data.polygons:
  moving=o.data.materials[p.material_index].name in ('M_LifeLeaves','M_LifeGrass')
  for li in p.loop_indices:col.data[li].color=(1 if moving else 0,1,1,1)
 bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE',colors_type='LINEAR')
 o.hide_set(True);parts.clear();return o
def leaf_mesh(centres,narrow=False):
 verts=[];faces=[];uvs=[]
 for centre,radius in centres:
  for j in range(85):
   p=Vector(centre)+Vector((random.uniform(-1,1),random.uniform(-1,1),random.uniform(-.65,.65)))*radius
   length=random.uniform(.10,.23) if narrow else random.uniform(.09,.17);width=length*(.18 if narrow else .48)
   a=random.random()*math.tau;d=Vector((math.cos(a),math.sin(a),random.uniform(-.45,.45))).normalized();s=Vector((-d.y,d.x,0))
   vs=[p-d*length,p-d*length*.3-s*width,p+d*length*.4-s*width*.8,p+d*length,p+d*length*.4+s*width*.8,p-d*length*.3+s*width,p+Vector((0,0,.016))]
   i=len(verts);verts.extend(vs);uvs.extend([(0.5,0),(0,.35),(0,.7),(.5,1),(1,.7),(1,.35),(.5,.5)])
   faces.extend([(i+k,i+(k+1)%6,i+6) for k in range(6)])
 me=bpy.data.meshes.new('Leaf fans');me.from_pydata(verts,[],faces);me.update();uv=me.uv_layers.new()
 for p in me.polygons:
  for li in p.loop_indices:uv.data[li].uv=uvs[me.loops[li].vertex_index]
 o=bpy.data.objects.new('Individual leaves',me);bpy.context.collection.objects.link(o);add(o,leaves)
def trunk_moss(radius=.21):
 for i in range(90):
  z=random.random()**1.7*1.3;a=random.uniform(.3,4.5);r=radius*(1-z*.20)
  lump((math.cos(a)*r,math.sin(a)*r,z),(.045+random.random()*.04,.045+random.random()*.04,.065+random.random()*.08))
for kind in ['Oak','Birch','Rowan','Willow']:
 h={'Oak':7.3,'Birch':9.2,'Rowan':5.8,'Willow':7.0}[kind];bm=birch if kind=='Birch' else bark;radius=.22 if kind in ['Oak','Willow'] else .16
 prev=Vector((0,0,0))
 for i in range(1,7):
  p=Vector((.12*math.sin(i*.8),.10*math.cos(i),h*i/6));tube(prev,p,radius*(1-(i-1)/7),radius*(1-i/7),bm);prev=p
 centres=[]
 for i in range(18):
  a=i*2.399;z=h*(.38+.52*i/18);spread=(1-(z/h-.45)**2)*({'Oak':2.4,'Birch':1.35,'Rowan':1.8,'Willow':2.6}[kind]);end=Vector((math.cos(a)*spread,math.sin(a)*spread,z+.55))
  start=Vector((0,0,z-.7));tube(start,end,.06,.013,bm)
  for j in [-1,1]:
   tip=end+Vector((math.cos(a+j*.7)*.65,math.sin(a+j*.7)*.65,.35 if kind!='Willow' else -.75));tube(end,tip,.022,.004,bm);centres.append((tip,.55 if kind!='Birch' else .40))
   if kind=='Willow':
    low=tip-Vector((0,0,1.2));tube(tip,low,.009,.002,bm);centres.extend([(low,.35),((low+tip)/2,.4)])
 leaf_mesh(centres,kind=='Willow');trunk_moss(radius);export('SM_Life'+kind)
# Replacement boulder preserves the original surface and gets actual raised cushions.
with bpy.data.libraries.load('C:/Rendevouz/Forest/ForestKit.blend',link=False) as (src,dst):dst.objects=['SM_MossBoulder']
o=dst.objects[0];bpy.context.collection.objects.link(o);o.hide_set(False);add(o,rockmat);o.data.update()
for p in o.data.polygons:
 if p.normal.z<.18 or p.center.z<-.1:continue
 ids=list(p.vertices)
 for j in range(5):
  a,b=random.random(),random.random()
  if a+b>1:a,b=1-a,1-b
  q=o.data.vertices[ids[0]].co*(1-a-b)+o.data.vertices[ids[1]].co*a+o.data.vertices[ids[2]].co*b+p.normal*.018
  lump(q,(random.uniform(.065,.14),random.uniform(.065,.14),random.uniform(.035,.085)))
export('SM_LifeMossRock')
trunk_moss(.20);export('SM_LifeTrunkMoss')
# Three segmented tapered blades per clump; UV V fixes roots while tips bend.
for variant in range(2):
 verts=[];faces=[];uvs=[]
 for blade in range(38):
  a=random.random()*math.tau;p=Vector((random.uniform(-.37,.37),random.uniform(-.37,.37),0));h=random.uniform(.22,.55)*(1 if variant==0 else .65);lean=Vector((math.cos(a),math.sin(a),0))*random.uniform(.1,.24);side=Vector((-math.sin(a),math.cos(a),0));w=random.uniform(.010,.026);start=len(verts)
  for j in range(5):
   t=j/4;c=p+Vector((0,0,h*t))+lean*t*t;half=w*(1-t)+.0008
   verts.extend([c-side*half,c+side*half]);uvs.extend([(0,t),(1,t)])
  for j in range(4):faces.append((start+j*2,start+j*2+1,start+j*2+3,start+j*2+2))
 me=bpy.data.meshes.new('Segmented blades');me.from_pydata(verts,[],faces);me.update();uv=me.uv_layers.new()
 for p in me.polygons:
  for li in p.loop_indices:uv.data[li].uv=uvs[me.loops[li].vertex_index]
 o=bpy.data.objects.new('Grass',me);bpy.context.collection.objects.link(o);add(o,grass);export('SM_LifeGrass'+str(variant))
# Fallen branches add smaller scale irregularity to the forest floor.
tube((-.7,0,.10),(.8,.1,.10),.12,.075)
for i in range(4):tube((i*.3-.5,0,.1),(i*.3-.35,(-1)**i*.45,.17),.035,.004)
for i in range(15):lump((random.uniform(-.6,.65),random.uniform(-.08,.08),.2),(.08,.07,.035))
export('SM_LifeDeadwood')
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'LivingForest.blend'));print('LIVING_FOREST_MODELS_OK')
