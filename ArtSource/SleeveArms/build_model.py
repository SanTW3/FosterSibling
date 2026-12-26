import bpy,math,random
from mathutils import Vector
from pathlib import Path
OUT=Path('C:/Rendevouz/SleeveArms')
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
random.seed(23)
# A tileable knit texture with paired diagonal stitches and fine heather yarn.
size=256;pixels=[]
for y in range(size):
    for x in range(size):
        u=(x%16)/16;v=(y%16)/16
        d=abs(v-(.12+.68*abs(2*u-1)))
        stitch=math.exp(-(d/.10)**2)
        seam=math.exp(-((min(u,1-u))/.07)**2)
        grain=(random.random()-.5)*.035
        c=.13+.07*stitch-.035*seam+grain
        pixels.extend((c*.85,c*.97,c*1.12,1))
img=bpy.data.images.new('T_SleeveKnit',width=size,height=size);img.pixels[:]=pixels;img.filepath_raw=str(OUT/'T_SleeveKnit.png');img.file_format='PNG';img.save();img.pack()
def mat(name,col):
    m=bpy.data.materials.new(name);m.diffuse_color=(*col,1);m.use_nodes=True;p=m.node_tree.nodes.get('Principled BSDF');p.inputs['Base Color'].default_value=(*col,1);p.inputs['Roughness'].default_value=.9;return m
sleeve=mat('M_SleeveKnit',(.14,.16,.19));n=sleeve.node_tree.nodes.new('ShaderNodeTexImage');n.image=img;sleeve.node_tree.links.new(n.outputs['Color'],sleeve.node_tree.nodes.get('Principled BSDF').inputs['Base Color'])
skin=mat('M_WarmMitten',(.83,.53,.12));cuff=mat('M_SleeveCuff',(.055,.065,.08))
arms=[]
for s,name in [(-1,'SM_StickArmLeft'),(1,'SM_StickArmRight')]:
    verts=[];faces=[];N=32;K=12
    for j in range(N+1):
        t=j/N
        # Slim, softly curved tube with a rounded fingerless end.
        p=Vector((s*(.26-.07*t),-.10-.45*t,-.32+.17*t+.025*math.sin(math.pi*t)))
        tangent=Vector((-s*.07,-.45,.17+.025*math.pi*math.cos(math.pi*t))).normalized()
        a=Vector((1,0,0));a=(a-tangent*a.dot(tangent)).normalized();b=tangent.cross(a)
        r=.027 if t<.77 else .025
        if .72<t<.79:r=.029
        if t>.91:r*=math.sqrt(max(.002,1-((t-.91)/.09)**2))
        for k in range(K):
            theta=k*math.tau/K;verts.append(p+r*(a*math.cos(theta)+b*math.sin(theta)))
    for j in range(N):
        for k in range(K):faces.append((j*K+k,j*K+(k+1)%K,(j+1)*K+(k+1)%K,(j+1)*K+k))
    faces.extend([tuple(reversed(range(K))),tuple(N*K+k for k in range(K))])
    m=bpy.data.meshes.new(name);m.from_pydata(verts,[],faces);m.update();o=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(o)
    for material in [sleeve,cuff,skin]:m.materials.append(material)
    uv=m.uv_layers.new(name='UVMap')
    for p in m.polygons:
        j=p.index//K;t=(j+.5)/N;p.material_index=0 if t<.72 else (1 if t<.79 else 2);p.use_smooth=True
        for li in p.loop_indices:
            vi=m.loops[li].vertex_index;row=vi//K;col=vi%K
            # unwrap seam, 4 tiles along the sleeve
            if p.index<N*K and p.index%K==K-1 and col==0:col=K
            uv.data[li].uv=(col/K,row/N*4)
    bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=str(OUT/(name+'.fbx')),use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)
    arms.append(o)
# Save editable mesh plus a first-person preview camera.
bpy.ops.object.camera_add(location=(0,0,0));cam=bpy.context.object;cam.rotation_euler=(math.pi/2,0,0);cam.data.lens=18;bpy.context.scene.camera=cam
bpy.ops.object.light_add(type='AREA',location=(0,-.2,.5));bpy.context.object.data.energy=60;bpy.context.object.data.size=1
scene=bpy.context.scene;scene.render.engine='CYCLES';scene.cycles.samples=24;scene.render.resolution_x=1280;scene.render.resolution_y=720;scene.render.resolution_percentage=100
scene.world.color=(.3,.3,.3);scene.render.film_transparent=True
bpy.ops.wm.save_as_mainfile(filepath=str(OUT/'StickSleeveArms.blend'));scene.render.filepath=str(OUT/'arms_preview.png');bpy.ops.render.render(write_still=True)
