import bpy,math,random
random.seed(54)
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
v=[];f=[];N=24;R=7
for shell in range(2):
 for j in range(R):
  x=14.8+j*1.5
  for k in range(N+1):
   a=k*math.pi/N;r=(1.85 if shell==0 else 6.8)+random.uniform(-.12,.12)
   v.append((x,math.cos(a)*r,math.sin(a)*r*(1.9 if shell==0 else 1.1)-.1))
def idx(s,j,k):return s*R*(N+1)+j*(N+1)+k
for s in range(2):
 for j in range(R-1):
  for k in range(N):
   q=[idx(s,j,k),idx(s,j+1,k),idx(s,j+1,k+1),idx(s,j,k+1)];f.append(q if s else q[::-1])
for j in [0,R-1]:
 for k in range(N):f.append([idx(0,j,k),idx(0,j,k+1),idx(1,j,k+1),idx(1,j,k)])
for k in [0,N]:
 for j in range(R-1):f.append([idx(0,j,k),idx(1,j,k),idx(1,j+1,k),idx(0,j+1,k)])
me=bpy.data.meshes.new('Rock tunnel');me.from_pydata(v,[],f);me.update();o=bpy.data.objects.new('SM_OrganicEntry',me);bpy.context.collection.objects.link(o);o.select_set(True);bpy.context.view_layer.objects.active=o
bpy.ops.object.mode_set(mode='EDIT');bpy.ops.mesh.select_all(action='SELECT');bpy.ops.mesh.normals_make_consistent(inside=False);bpy.ops.uv.smart_project();bpy.ops.object.mode_set(mode='OBJECT')
bpy.ops.export_scene.fbx(filepath='C:/Rendevouz/OrganicEntry/SM_OrganicEntry.fbx',use_selection=True,axis_forward='-Y',axis_up='Z')
bpy.ops.wm.save_as_mainfile(filepath='C:/Rendevouz/OrganicEntry/OrganicEntry.blend')
