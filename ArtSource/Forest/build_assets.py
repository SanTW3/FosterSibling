import bpy,math,random
from mathutils import Vector
from pathlib import Path
OUT=Path('C:/Rendevouz/Forest');random.seed(45)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
def mat(n,c):
 m=bpy.data.materials.new(n);m.diffuse_color=(*c,1);return m
mats=[mat('M_ForestBark',(.12,.085,.055)),mat('M_NeedlesDeep',(.045,.085,.055)),mat('M_Needles',(.085,.15,.08)),mat('M_NeedlesTips',(.16,.22,.10)),mat('M_ForestRock',(.23,.25,.22)),mat('M_Moss',(.12,.18,.065)),mat('M_Birch',(.49,.48,.38))]
parts=[]
def add(o,m):o.data.materials.append(m);parts.append(o);return o
def tube(a,b,r1,r2,m):
 a,b=Vector(a),Vector(b);bpy.ops.mesh.primitive_cone_add(vertices=7,radius1=r1,radius2=r2,depth=(b-a).length,location=(a+b)/2);o=bpy.context.object;o.rotation_euler=(b-a).to_track_quat('Z','Y').to_euler();return add(o,m)
def bough(base,angle,length,width):
 # Serrated evergreen branch, with shallow volume and distinct triangular tips.
 verts=[];faces=[];d=Vector((math.cos(angle),math.sin(angle),0));side=Vector((-d.y,d.x,0));base=Vector(base)
 for j in range(7):
  t=j/6;p=base+d*length*t+Vector((0,0,-.13*length*math.sin(math.pi*t)+.12*t));w=width*(1-t)**.65*(1 if j%2==0 else .67)+.015
  verts.extend([p-side*w,p+Vector((0,0,.10*(1-t))),p+side*w,p-Vector((0,0,.07*(1-t)))])
 for j in range(6):
  for k in range(4):faces.append((j*4+k,j*4+(k+1)%4,(j+1)*4+(k+1)%4,(j+1)*4+k))
 faces.append((0,3,2,1));faces.append((24,25,26,27))
 me=bpy.data.meshes.new('needles');me.from_pydata(verts,[],faces);me.update();o=bpy.data.objects.new('needles',me);bpy.context.collection.objects.link(o)
 for m in mats[1:4]:me.materials.append(m)
 for p in me.polygons:p.material_index=random.choices([0,1,2],[3,5,2])[0]
 parts.append(o)
def export(name):
 bpy.ops.object.select_all(action='DESELECT')
 for o in parts:o.select_set(True)
 bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();o=bpy.context.object;o.name=name
 bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
 bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.uv.smart_project(angle_limit=1.15,island_margin=.01);bpy.ops.object.mode_set(mode='OBJECT')
 bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',bake_anim=False,mesh_smooth_type='FACE')
 o.hide_set(True);parts.clear()
for variant in range(2):
 height=8.8-variant*1.3;tube((0,0,0),(.10,0,height),.21,.035,mats[0])
 for i in range(8):
  z=2.5+i*(height-2.9)/8;length=(height-z)*.36
  for j in range(7):
   angle=j*math.tau/7+i*.69+variant;base=(.03,0,z);end=(length*math.cos(angle),length*math.sin(angle),z-.12)
   tube(base,end,.035,.008,mats[0]);bough(base,angle,length,.50*(1-i/10))
   for k in [1,2]:
    start=Vector(base)+(Vector(end)-Vector(base))*k/3
    for s in [-1,1]:bough(start,angle+s*.58,length*(1-k/3)*.75,.19)
 tube((0,0,height-.8),(.1,0,height+.2),.09,0,mats[2]);export('SM_ForestPine'+str(variant+1))
tube((0,0,0),(.25,0,7),.18,.035,mats[6])
for i in range(9):
 a=i*2.4;z=3+i*.38;end=(math.cos(a)*1.3,math.sin(a)*1.3,z+.7);tube((.12,0,z),end,.06,.012,mats[6])
 bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=1,location=end);o=bpy.context.object;o.scale=(1.2,.9,.65);add(o,mats[2+i%2])
export('SM_ForestBirch')
bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=2,radius=1);o=bpy.context.object
for v in o.data.vertices:v.co*=random.uniform(.82,1.17)
o.data.materials.append(mats[4]);o.data.materials.append(mats[5])
for p in o.data.polygons:p.material_index=1 if p.center.z>.3 else 0
parts.append(o);export('SM_MossBoulder')
for i in range(7):
 a=i*math.tau/7;d=Vector((math.cos(a),math.sin(a),0))
 for j in range(1,8):
  t=j/8;center=d*.65*t+Vector((0,0,.45*math.sin(t*math.pi*.9)))
  for s in [-1,1]:
   side=Vector((-d.y,d.x,0))*s;tip=center+side*.22*(1-t)+d*.07
   verts=[center-d*.018,tip,center+d*.10,center+Vector((0,0,.018))]
   me=bpy.data.meshes.new('frond');me.from_pydata(verts,[],[(0,1,3),(1,2,3),(2,0,3),(2,1,0)]);me.update();o=bpy.data.objects.new('frond',me);bpy.context.collection.objects.link(o);add(o,mats[3])
export('SM_ForestFern')
# Pixel-scale terrain textures for the retro palette.
for name,base in [('T_ForestSoil',(.22,.17,.10)),('T_ForestMoss',(.14,.18,.075)),('T_ForestBark',(.17,.12,.075)),('T_ForestStone',(.28,.30,.26))]:
 size=128;px=[]
 for y in range(size):
  for x in range(size):
   n=random.random()*.40+.78+.13*math.sin(x*.23+y*.17)*math.sin(y*.3)
   if 'Bark' in name:n*=.75+.30*math.sin(x*.62+math.sin(y*.13))**2
   if random.random()<.04:n*=1.4
   px.extend([min(1,c*n) for c in base]+[1])
 im=bpy.data.images.new(name,width=size,height=size);im.pixels[:]=px;im.filepath_raw=str(OUT/(name+'.png'));im.file_format='PNG';im.save()
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'ForestKit.blend'));print('FOREST_KIT_OK')
