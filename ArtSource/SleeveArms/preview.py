import bpy,math
from mathutils import Vector
p='C:/Rendevouz/SleeveArms/StickSleeveArms.blend'
bpy.ops.wm.open_mainfile(filepath=p)
scene=bpy.context.scene;cam=scene.camera;cam.rotation_euler=(-math.pi/2,0,0)
# Show the sleeves from the side in a clear material/shape preview.
cam.location=(.85,.25,.4);cam.rotation_euler=(Vector((0,-.32,-.2))-cam.location).to_track_quat('-Z','Y').to_euler();cam.data.type='ORTHO';cam.data.ortho_scale=1
scene.render.film_transparent=False;scene.world.color=(.24,.24,.24)
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            a=area.spaces.active;a.region_3d.view_location=Vector((0,-.32,-.2));a.region_3d.view_distance=1.1;a.region_3d.view_rotation=cam.rotation_euler.to_quaternion();a.shading.type='MATERIAL'
bpy.ops.wm.save_as_mainfile(filepath=p)
scene.render.filepath='C:/Rendevouz/SleeveArms/arms_preview.png';bpy.ops.render.render(write_still=True)
