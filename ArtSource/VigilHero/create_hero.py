import bpy, math, random, json
from mathutils import Vector
from pathlib import Path
OUT=Path('C:/Rendevouz/Hero'); OUT.mkdir(exist_ok=True)
bpy.ops.object.select_all(action='SELECT'); bpy.ops.object.delete(use_global=False)
random.seed(12)
parts=[]
def mat(name,color,metal=0,rough=.65):
    m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
    p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*color,1);p.inputs['Metallic'].default_value=metal;p.inputs['Roughness'].default_value=rough
    return m
skin=mat('Porcelain warm skin',(.83,.56,.38));hair=mat('Midnight blue hair',(.035,.047,.068));hairlight=mat('Slate hair facets',(.055,.072,.10))
coat=mat('Charcoal jacket',(.035,.042,.055));trim=mat('Graphite seams',(.085,.098,.12));shirt=mat('Ink shirt',(.022,.027,.042));leather=mat('Boot leather',(.016,.020,.028));silver=mat('Antique silver',(.40,.47,.52),.65,.3)
black=mat('Eye ink',(.002,.004,.009),0,.27);blue=mat('Iris blue',(.025,.22,.42),.1,.3);cyan=mat('Iris lower glint',(.08,.52,.73),.1,.25);white=mat('Eye highlights',(.95,.98,1),0,.2);blush=mat('Soft rose cheeks',(.83,.32,.27));mouth=mat('Mouth',(.24,.08,.06))
def finish(o,name,m,bone):
    o.name=name;o.data.materials.append(m)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bone:
        g=o.vertex_groups.new(name=bone);g.add(list(range(len(o.data.vertices))),1,'REPLACE');parts.append(o)
    for p in o.data.polygons:p.use_smooth=True
    return o
def ell(name,loc,scale,m,bone,segments=24,rings=16):
    bpy.ops.mesh.primitive_uv_sphere_add(segments=segments,ring_count=rings,location=loc);o=bpy.context.object;o.scale=scale;return finish(o,name,m,bone)
def box(name,loc,scale,m,bone,bevel=.03):
    bpy.ops.mesh.primitive_cube_add(size=1,location=loc);o=bpy.context.object;o.scale=scale
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    if bevel:
        mod=o.modifiers.new('Soft tailored edges','BEVEL');mod.width=bevel;mod.segments=3;bpy.ops.object.modifier_apply(modifier=mod.name)
    return finish(o,name,m,bone)
def link(name,a,b,r,m,bone):
    a,b=Vector(a),Vector(b);o=ell(name,(a+b)/2,(r,r,(b-a).length/2+r*.3),m,bone,16,12);o.rotation_mode='QUATERNION';o.rotation_quaternion=(b-a).to_track_quat('Z','Y');return o
def tuft(name,points,width,depth,m):
    # Sculpted tapered locks, not straight cones: curved centreline and flattened cross-section.
    verts=[];faces=[];n=8
    for j,p in enumerate(points):
        t=j/(len(points)-1);radius=(math.sin(math.pi*(.2+.8*t))**.8 if j<len(points)-1 else .008)
        for k in range(n):
            ang=2*math.pi*k/n;verts.append((p[0]+math.cos(ang)*width*radius,p[1]+math.sin(ang)*depth*radius,p[2]))
    for j in range(len(points)-1):
        for k in range(n):faces.append((j*n+k,j*n+(k+1)%n,(j+1)*n+(k+1)%n,(j+1)*n+k))
    faces.append(tuple(reversed(range(n))));faces.append(tuple((len(points)-1)*n+k for k in range(n)))
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(verts,[],faces);mesh.update();o=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(o);return finish(o,name,m,'head')
# Body: compact layered outfit, shorts, strapped boots and fingerless gloves.
box('Shirt',(0,0,.79),(.39,.26,.44),shirt,'spine',.07)
box('Belt',(0,-.012,.575),(.43,.29,.065),leather,'pelvis',.014)
box('Belt buckle',(0,-.164,.575),(.075,.018,.053),silver,'pelvis',.008)
for sign,side in [(-1,'R'),(1,'L')]:
    x=.128*sign
    box('Shorts '+side,(x,0,.435),(.23,.29,.27),coat,'thigh.'+side,.06)
    box('Shorts hem '+side,(x,-.002,.327),(.235,.295,.034),trim,'thigh.'+side,.012)
    ell('Knee '+side,(x,0,.275),(.075,.08,.08),skin,'shin.'+side)
    box('Boot shaft '+side,(x,.008,.173),(.17,.21,.20),leather,'shin.'+side,.045)
    box('Boot toe '+side,(x,-.054,.064),(.19,.30,.12),leather,'foot.'+side,.04)
    box('Boot sole '+side,(x,-.054,.027),(.195,.31,.045),trim,'foot.'+side,.014)
    for z in [.13,.20]:box('Boot strap '+side,(x,-.107,z),(.177,.018,.027),trim,'shin.'+side,.007)
    panel=box('Open jacket panel '+side,(sign*.175,-.018,.775),(.15,.32,.53),coat,'spine',.04);panel.rotation_euler[1]=sign*-.08
    link('Silver jacket piping '+side,(sign*.103,-.19,.55),(sign*.11,-.19,.97),.009,silver,'spine')
    box('Chest pocket '+side,(sign*.18,-.187,.86),(.092,.019,.105),trim,'spine',.01)
    ell('Pocket stud '+side,(sign*.18,-.204,.883),(.012,.006,.012),silver,'spine',12,8)
    # Relaxed arms; axes leave clear silhouettes beside jacket.
    a=(sign*.245,0,.98);b=(sign*.35,-.005,.78);c=(sign*.40,-.025,.61)
    link('Sleeve '+side,a,(sign*.315,0,.84),.105,coat,'upper_arm.'+side)
    link('Forearm '+side,b,c,.064,skin,'forearm.'+side)
    box('Glove cuff '+side,(sign*.395,-.02,.64),(.15,.17,.10),leather,'hand.'+side,.022)
    ell('Glove '+side,(sign*.416,-.027,.565),(.083,.09,.09),leather,'hand.'+side)
    ell('Fingers '+side,(sign*.42,-.075,.525),(.062,.05,.035),skin,'hand.'+side)
    box('Cuff plate '+side,(sign*.397,-.111,.64),(.075,.015,.047),silver,'hand.'+side,.008)
    ell('Collar '+side,(sign*.08,-.04,1.02),(.09,.15,.05),trim,'spine')
ell('Neck',(0,0,1.035),(.095,.085,.10),skin,'spine')
# Broad rounded head and painted-looking facial geometry.
box('Face',(0,-.016,1.365),(.77,.59,.65),skin,'head',.205)
for s in [-1,1]:
    ell('Ear',(s*.388,.005,1.34),(.075,.055,.10),skin,'head')
    ell('Inner ear',(s*.414,-.038,1.34),(.026,.014,.057),blush,'head')
    x=s*.177
    ell('Large black eye',(x,-.312,1.365),(.075,.016,.137),black,'head')
    ell('Blue iris',(x,-.329,1.337),(.048,.008,.096),blue,'head')
    ell('Dark pupil',(x,-.338,1.365),(.033,.005,.088),black,'head')
    ell('Blue bottom iris',(x,-.338,1.29),(.028,.005,.016),cyan,'head')
    ell('Eye sparkle',(x-.025,-.344,1.435),(.013,.006,.018),white,'head',12,8)
    ell('Small sparkle',(x+.022,-.342,1.31),(.006,.004,.008),white,'head',12,8)
    lid=box('Upper eyelid',(x,-.325,1.482),(.159,.026,.027),black,'head',.012);lid.rotation_euler[1]=s*-.08
    brow=box('Eyebrow',(x,-.306,1.533),(.14,.022,.025),hair,'head',.008);brow.rotation_euler[1]=s*-.15
    ell('Cheek',(s*.268,-.304,1.23),(.052,.008,.026),blush,'head')
    ell('Cheek gleam',(s*.283,-.314,1.245),(.012,.004,.006),white,'head',12,8)
link('Quiet mouth',(-.045,-.316,1.147),(.045,-.316,1.147),.004,mouth,'head')
# Hair cap sits behind forehead; large asymmetrical layered fringe.
ell('Hair crown',(0,.032,1.60),(.418,.32,.235),hair,'head')
ell('Hair back',(0,.18,1.40),(.365,.22,.31),hair,'head')
for i in range(9):
    x=-.34+i*.083; tipz=1.32+(.10 if i%3==0 else 0)+.10*abs(x)/.34
    tuft('Swept fringe %02d'%i,[(x+.12,-.10,1.76),(x+.055,-.26,1.66),(x,-.334,1.53),(x-.055,-.34,tipz)],.083,.035,hairlight if i%3==1 else hair)
for s in [-1,1]:
    tuft('Long side lock',[(s*.31,0,1.71),(s*.395,-.08,1.53),(s*.40,-.13,1.29),(s*.34,-.16,1.06)],.085,.075,hair)
    for i in range(5):
        z=1.31+i*.095
        tuft('Side swept spike',[(s*.29,.09,z+.13),(s*.39,.17,z+.07),(s*(.48+.04*(i%2)),.23,z-.025)],.08,.07,hairlight if i%2 else hair)
for i,(x,y,z) in enumerate([(-.22,.04,1.99),(.04,.05,2.03),(.26,.12,1.94),(-.32,.18,1.86),(.12,.31,1.89)]):
    tuft('Crown spike',[(x*.5,y*.4,1.67),(x*.8,y*.8,1.80),(x,y,z)],.12,.08,hairlight if i%2 else hair)
# Rig with explicit weights, independent of automatic heat weighting.
bpy.ops.object.select_all(action='DESELECT');bpy.ops.object.armature_add(enter_editmode=True,location=(0,0,0));rig=bpy.context.object;rig.name='VigilHero_Rig';arm=rig.data;arm.name='VigilHero_Skeleton';arm.edit_bones.remove(arm.edit_bones[0])
def bone(n,a,b,parent=None):
    e=arm.edit_bones.new(n);e.head=a;e.tail=b
    if parent:e.parent=arm.edit_bones[parent]
bone('root',(0,0,0),(0,0,.15));bone('pelvis',(0,0,.54),(0,0,.66),'root');bone('spine',(0,0,.66),(0,0,1.04),'pelvis');bone('head',(0,0,1.04),(0,0,1.72),'spine')
for s,side in [(-1,'R'),(1,'L')]:
    bone('thigh.'+side,(s*.128,0,.54),(s*.128,0,.29),'pelvis');bone('shin.'+side,(s*.128,0,.29),(s*.128,0,.08),'thigh.'+side);bone('foot.'+side,(s*.128,0,.08),(s*.128,-.15,.06),'shin.'+side)
    bone('upper_arm.'+side,(s*.245,0,.98),(s*.35,-.005,.78),'spine');bone('forearm.'+side,(s*.35,-.005,.78),(s*.40,-.025,.61),'upper_arm.'+side);bone('hand.'+side,(s*.40,-.025,.61),(s*.42,-.05,.52),'forearm.'+side)
bpy.ops.object.mode_set(mode='OBJECT');rig.show_in_front=True
bpy.ops.object.select_all(action='DESELECT')
for p in parts:p.select_set(True)
bpy.context.view_layer.objects.active=parts[0];bpy.ops.object.join();mesh=bpy.context.object;mesh.name='SK_VigilHero';mesh.parent=rig
mod=mesh.modifiers.new('Vigil deformation','ARMATURE');mod.object=rig
# Export neutral skeletal mesh in centimetres through FBX scene conversion.
def select_rig():
    bpy.ops.object.select_all(action='DESELECT');mesh.select_set(True);rig.select_set(True);bpy.context.view_layer.objects.active=rig
select_rig()
export=dict(use_selection=True,object_types={'ARMATURE','MESH'},add_leaf_bones=False,axis_forward='-Y',axis_up='Z',apply_unit_scale=True)
bpy.ops.export_scene.fbx(filepath=str(OUT/'SK_VigilHero.fbx'),bake_anim=False,**export)
scene=bpy.context.scene;scene.render.fps=24
for name,frames in [('Idle',49),('Walk',25)]:
    rig.animation_data_create();action=bpy.data.actions.new(name);rig.animation_data.action=action;scene.frame_start=1;scene.frame_end=frames
    for f in range(1,frames+1,2):
        phase=(f-1)/(frames-1)*2*math.pi
        for pb in rig.pose.bones:pb.rotation_mode='XYZ';pb.rotation_euler=(0,0,0);pb.location=(0,0,0)
        if name=='Walk':
            for s,side in [(1,'L'),(-1,'R')]:
                rig.pose.bones['thigh.'+side].rotation_euler.x=.46*math.sin(phase)*s
                rig.pose.bones['shin.'+side].rotation_euler.x=-.25*max(0,math.sin(phase)*s)
                rig.pose.bones['upper_arm.'+side].rotation_euler.x=-.32*math.sin(phase)*s
            rig.pose.bones['pelvis'].location.y=.018*(1-math.cos(phase*2))
        else:
            rig.pose.bones['spine'].rotation_euler.x=.018*math.sin(phase)
            rig.pose.bones['head'].rotation_euler.z=.022*math.sin(phase)
        for pb in rig.pose.bones:
            pb.keyframe_insert('rotation_euler',frame=f);pb.keyframe_insert('location',frame=f)
    select_rig();bpy.ops.export_scene.fbx(filepath=str(OUT/('A_Vigil'+name+'.fbx')),bake_anim=True,bake_anim_use_all_actions=False,bake_anim_use_nla_strips=False,bake_anim_simplify_factor=0,**export)
    action.use_fake_user=True
rig.animation_data.action=bpy.data.actions.get('Idle');scene.frame_start=1;scene.frame_end=49;scene.frame_set(1)
# Studio saved in .blend, excluded from FBX export.
floor=mat('Studio ground',(.105,.13,.17));bpy.ops.mesh.primitive_plane_add(size=200);o=bpy.context.object;o.name='Studio floor';o.data.materials.append(floor)
def track(o,point):o.rotation_euler=(Vector(point)-o.location).to_track_quat('-Z','Y').to_euler()
for name,pos,power,size in [('Key',(-3,-4,5),450,4),('Fill',(3,-2,3),220,3),('Rim',(1,3,4),550,3)]:
    bpy.ops.object.light_add(type='AREA',location=pos);o=bpy.context.object;o.name=name;o.data.energy=power;o.data.shape='DISK';o.data.size=size;track(o,(0,0,1))
bpy.ops.object.camera_add(location=(3,-6,2.6));cam=bpy.context.object;track(cam,(0,0,1));cam.data.type='ORTHO';cam.data.ortho_scale=2.65;scene.camera=cam
scene.render.engine='CYCLES';scene.cycles.samples=32;scene.render.resolution_x=1000;scene.render.resolution_y=1100;scene.render.resolution_percentage=100
scene.world.color=(.23,.23,.23);scene.view_settings.view_transform='AgX'
select_rig();bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'VigilHero.blend'))
scene.render.filepath=str(OUT/'VigilHero_preview.png');bpy.ops.render.render(write_still=True)
report={'blender':bpy.app.version_string,'vertices':len(mesh.data.vertices),'triangles':sum(len(p.vertices)-2 for p in mesh.data.polygons),'bones':len(rig.data.bones),'actions':[a.name for a in bpy.data.actions]}
(OUT/'model_report.json').write_text(json.dumps(report,indent=2));print('HERO_MODEL_OK',report)
