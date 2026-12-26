import bpy,bmesh
from mathutils import Vector
bpy.ops.wm.open_mainfile(filepath='C:/Users/rapos/Documents/Unreal Projects/FuhPuh 5.8/ArtSource/VigilHero/VigilHero.blend')
body=bpy.data.objects['SK_VigilHero'];world=body.matrix_world.copy()
bm=bmesh.new();bm.from_mesh(body.data);seen=set();remove=[]
for v in bm.verts:
    if v in seen:continue
    todo=[v];group=[];seen.add(v)
    while todo:
        q=todo.pop();group.append(q)
        for e in q.link_edges:
            n=e.other_vert(q)
            if n not in seen:seen.add(n);todo.append(n)
    center=sum((world@q.co for q in group),Vector())/len(group)
    if not(abs(center.x)>.27 and .50<center.z<1.06):remove.extend(group)
bmesh.ops.delete(bm,geom=remove,context='VERTS')
for v in bm.verts:
    p=world@v.co;s=1 if p.x>0 else -1;t=(1.005-p.z)/.505
    # Continuous arms extend forwards from below the camera, with the fists inside the lower corners.
    centerx=.19+.231*t
    v.co=Vector((s*(.27-.085*t)+(p.x-s*centerx)*.85,-(.12+.40*t),-.30+.14*t+p.y*.55))
bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces));bm.to_mesh(body.data);bm.free()
body.parent=None;body.matrix_world.identity();body.modifiers.clear();body.vertex_groups.clear();body.name='SM_FirstPersonArms'
for o in list(bpy.data.objects):
    if o!=body:bpy.data.objects.remove(o,do_unlink=True)
bpy.context.view_layer.objects.active=body;body.select_set(True)
bpy.ops.export_scene.fbx(filepath='C:/Rendevouz/FirstPersonOnly/SM_FirstPersonArms.fbx',use_selection=True,object_types={'MESH'},axis_forward='-Y',axis_up='Z',mesh_smooth_type='FACE',bake_anim=False)
bpy.ops.wm.save_as_mainfile(filepath='C:/Rendevouz/FirstPersonOnly/FirstPersonArms.blend')
print('ARMS_OK',len(body.data.vertices))
