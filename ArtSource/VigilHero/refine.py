import bpy,bmesh,math,json
from mathutils import Vector
from pathlib import Path
OUT=Path('C:/Rendevouz/Hero/Refine')
bpy.ops.wm.open_mainfile(filepath=str(OUT/'BeforeRefine.blend'))
scene=bpy.context.scene;rig=bpy.data.objects['VigilHero_Rig'];body=bpy.data.objects['SK_VigilHero']
scene.frame_set(1);rig.data.pose_position='REST'
# Remove only the old hair masses and detached arm parts. Preserve the rest of the saved model.
bm=bmesh.new();bm.from_mesh(body.data);seen=set();remove=[]
for v in bm.verts:
    if v in seen:continue
    group=[];todo=[v];seen.add(v)
    while todo:
        q=todo.pop();group.append(q)
        for e in q.link_edges:
            n=e.other_vert(q)
            if n not in seen:seen.add(n);todo.append(n)
    coords=[body.matrix_world@q.co for q in group];center=sum(coords,Vector())/len(coords)
    height=max(p.z for p in coords)-min(p.z for p in coords)
    mats={body.data.materials[f.material_index].name for q in group for f in q.link_faces}
    oldhair=any('hair' in m for m in mats) and height>.08
    oldarm=abs(center.x)>.27 and .50<center.z<1.06
    if oldhair or oldarm:remove.extend(group)
bmesh.ops.delete(bm,geom=remove,context='VERTS');bm.to_mesh(body.data);bm.free()
hair=bpy.data.materials['Midnight blue hair'];hair.diffuse_color=(.035,.047,.068,1)
parts=[];locks=[]
def mesh_obj(name,verts,faces,materials):
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update();o=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(o)
    for mat in materials:m.materials.append(mat)
    for p in m.polygons:p.use_smooth=True
    return o
def activate(o):
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
def ell(loc,scale):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=40,ring_count=24,location=loc);o=bpy.context.object;o.scale=scale;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);o.data.materials.append(hair);locks.append(o)
def lock(points,width,depth):
    p0,p1,p2,p3=map(Vector,points);verts=[];faces=[];N=20;K=12
    for j in range(N+1):
        t=j/N;pos=(1-t)**3*p0+3*(1-t)**2*t*p1+3*(1-t)*t*t*p2+t**3*p3
        tangent=(3*(1-t)**2*(p1-p0)+6*(1-t)*t*(p2-p1)+3*t*t*(p3-p2)).normalized()
        axis=Vector((1,0,0));axis=(axis-tangent*axis.dot(tangent)).normalized();other=tangent.cross(axis).normalized()
        radius=max(.004,(1-t)**.65*(.85+.65*math.sin(math.pi*t)))
        for k in range(K):
            a=2*math.pi*k/K;verts.append(pos+radius*(axis*width*math.cos(a)+other*depth*math.sin(a)))
    for j in range(N):
        for k in range(K):faces.append((j*K+k,j*K+(k+1)%K,(j+1)*K+(k+1)%K,(j+1)*K+k))
    faces.extend([tuple(reversed(range(K))),tuple(N*K+k for k in range(K))]);locks.append(mesh_obj('Swept hair',verts,faces,[hair]))
ell((0,.035,1.60),(.419,.326,.24));ell((0,.16,1.42),(.375,.235,.30))
# Broad curved locks grow from inside the crown; their roots are fused into one surface.
for i,x in enumerate([-.32,-.19,-.04,.12,.28]):
    z=[1.40,1.38,1.32,1.43,1.48][i]
    lock([(x*.45,.01,1.72),(x+.17,-.20,1.84),(x+.055,-.35,1.60),(x-.075,-.349,z)],.115,.055)
for s in [-1,1]:
    lock([(s*.22,.04,1.70),(s*.40,-.04,1.65),(s*.45,-.16,1.35),(s*.35,-.18,1.09)],.09,.09)
    for i in range(3):
        z=1.28+i*.14
        lock([(s*.22,.17,z+.22),(s*.37,.25,z+.20),(s*.44,.27,z+.04),(s*.49,.29,z)],.09,.075)
lock([(-.17,.06,1.70),(-.03,.08,1.92),(.22,.12,1.89),(.35,.15,2.00)],.18,.11)
lock([(-.25,.14,1.65),(-.33,.20,1.82),(-.19,.25,1.85),(-.12,.29,1.94)],.14,.10)
activate(locks[0])
for o in locks:o.select_set(True)
bpy.ops.object.join();h=bpy.context.object;h.name='Unified swept hair'
mod=h.modifiers.new('Fuse all roots','REMESH');mod.mode='VOXEL';mod.voxel_size=.007;mod.use_smooth_shade=True;bpy.ops.object.modifier_apply(modifier=mod.name)
mod=h.modifiers.new('Soften transitions','SMOOTH');mod.factor=1.1;mod.iterations=5;bpy.ops.object.modifier_apply(modifier=mod.name)
mod=h.modifiers.new('Game topology','DECIMATE');mod.ratio=.35;bpy.ops.object.modifier_apply(modifier=mod.name)
h.data.materials.clear();h.data.materials.append(hair)
for p in h.data.polygons:p.use_smooth=True
g=h.vertex_groups.new(name='head');g.add(list(range(len(h.data.vertices))),1,'REPLACE');parts.append(h)
# Arms are continuous ring meshes with blended weights across shoulder, elbow and wrist.
skin=bpy.data.materials['Porcelain warm skin'];coat=bpy.data.materials['Charcoal jacket'];leather=bpy.data.materials['Boot leather'];silver=bpy.data.materials['Antique silver']
for s,side in [(-1,'R'),(1,'L')]:
    rings=[(.19,0,1.005,.075),(.245,0,.975,.103),(.28,0,.91,.104),(.31,-.002,.85,.094),(.322,-.003,.825,.085),(.33,-.004,.812,.068),(.35,-.005,.78,.066),(.365,-.011,.73,.063),(.385,-.018,.685,.065),(.393,-.022,.67,.080),(.40,-.025,.61,.081),(.417,-.035,.565,.084),(.42,-.055,.54,.073),(.421,-.06,.51,.05),(.421,-.06,.50,.006)]
    verts=[];faces=[];K=20
    for x,y,z,r in rings:
        for k in range(K):
            a=k*2*math.pi/K;verts.append((s*(x+r*math.cos(a)),y+r*math.sin(a),z))
    for j in range(len(rings)-1):
        for k in range(K):faces.append((j*K+k,j*K+(k+1)%K,(j+1)*K+(k+1)%K,(j+1)*K+k))
    faces.extend([tuple(reversed(range(K))),tuple((len(rings)-1)*K+k for k in range(K))])
    arm=mesh_obj('Continuous arm '+side,verts,faces,[coat,skin,leather]);parts.append(arm)
    for p in arm.data.polygons:
        z=sum(arm.data.vertices[v].co.z for v in p.vertices)/len(p.vertices);p.material_index=0 if z>.819 else (2 if .537<z<.683 else 1)
    groups={n:arm.vertex_groups.new(name=n) for n in ['spine','upper_arm.'+side,'forearm.'+side,'hand.'+side]}
    for v in arm.data.vertices:
        z=v.co.z
        if z>.94:
            a=max(0,min(1,(z-.94)/.085));weights={'spine':a,'upper_arm.'+side:1-a}
        elif z>.74:
            a=max(0,min(1,(z-.74)/.09));weights={'upper_arm.'+side:a,'forearm.'+side:1-a}
        else:
            a=max(0,min(1,(z-.62)/.09));weights={'forearm.'+side:a,'hand.'+side:1-a}
        for n,w in weights.items():
            if w>0:groups[n].add([v.index],w,'REPLACE')
    # Small metal cuff trim remains attached to the hand.
    bpy.ops.mesh.primitive_cube_add(size=1,location=(s*.397,-.105,.645));o=bpy.context.object;o.scale=(.075,.018,.044);bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    mod=o.modifiers.new('Rounded cuff','BEVEL');mod.width=.007;mod.segments=3;bpy.ops.object.modifier_apply(modifier=mod.name);o.data.materials.append(silver)
    g=o.vertex_groups.new(name='hand.'+side);g.add(list(range(len(o.data.vertices))),1,'REPLACE');parts.append(o)
# Recalculate winding, join into the existing skinned mesh and retain all animations.
for o in parts:
    b=bmesh.new();b.from_mesh(o.data);bmesh.ops.recalc_face_normals(b,faces=list(b.faces));b.to_mesh(o.data);b.free()
activate(body)
for o in parts:o.select_set(True)
bpy.ops.object.join()
rig.data.pose_position='POSE';action=rig.animation_data.action;rig.animation_data.action=None
for pb in rig.pose.bones:pb.rotation_euler=(0,0,0);pb.location=(0,0,0)
activate(body);rig.select_set(True)
opts=dict(use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,mesh_smooth_type='FACE')
bpy.ops.export_scene.fbx(filepath=str(OUT/'SK_VigilHero.fbx'),bake_anim=False,**opts)
rig.animation_data.action=bpy.data.actions['Idle'];scene.frame_set(1)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            a=area.spaces.active;a.region_3d.view_location=Vector((0,0,1.03));a.region_3d.view_distance=3.5;a.region_3d.view_rotation=scene.camera.rotation_euler.to_quaternion();a.shading.type='MATERIAL';a.overlay.show_overlays=False
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'VigilHero.blend'))
scene.render.filepath=str(OUT/'VigilHero_preview.png');scene.cycles.samples=32;bpy.ops.render.render(write_still=True)
rig.animation_data.action=bpy.data.actions['Walk'];scene.frame_set(7);scene.render.filepath=str(OUT/'Walk_check.png');bpy.ops.render.render(write_still=True)
print('REFINE_OK',len(body.data.vertices),'vertices')
