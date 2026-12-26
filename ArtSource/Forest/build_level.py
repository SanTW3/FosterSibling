import unreal as u,math,random,json
from pathlib import Path
random.seed(45);ROOT='/Game/RetroPrototype/Forest';WORK=Path('C:/Rendevouz/Forest')
assets=u.EditorAssetLibrary;tools=u.AssetToolsHelpers.get_asset_tools();lib=u.MaterialEditingLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/RetroPrototype/Maps/L_Prototype')
before=list(actors.get_all_level_actors());assert not any(a.get_actor_label().startswith('Forest /') for a in before),'Forest already exists'
def imp(name,opt=None):
 if assets.does_asset_exist(ROOT+'/'+Path(name).stem):return assets.load_asset(ROOT+'/'+Path(name).stem)
 t=u.AssetImportTask();t.filename=str(WORK/name);t.destination_path=ROOT;t.destination_name=Path(name).stem;t.automated=True;t.replace_existing=True;t.save=True
 if opt:t.options=opt;t.factory=u.FbxFactory()
 tools.import_asset_tasks([t]);return assets.load_asset(ROOT+'/'+Path(name).stem)
textures={n:imp(n+'.png') for n in ['T_ForestSoil','T_ForestMoss','T_ForestBark','T_ForestStone']}
for t in textures.values():t.set_editor_property('filter',u.TextureFilter.TF_NEAREST);assets.save_loaded_asset(t)
def material(name,color,tex=None,tiling=1):
 m=assets.load_asset(ROOT+'/'+name) or tools.create_asset(name,ROOT,u.Material,u.MaterialFactoryNew());lib.delete_all_material_expressions(m)
 if tex:
  n=lib.create_material_expression(m,u.MaterialExpressionTextureSample);n.set_editor_property('texture',textures[tex]);uv=lib.create_material_expression(m,u.MaterialExpressionTextureCoordinate);uv.set_editor_property('u_tiling',tiling);uv.set_editor_property('v_tiling',tiling);lib.connect_material_expressions(uv,'',n,'Coordinates');lib.connect_material_property(n,'RGB',u.MaterialProperty.MP_BASE_COLOR)
 else:
  n=lib.create_material_expression(m,u.MaterialExpressionConstant3Vector);n.set_editor_property('constant',u.LinearColor(*color,1));lib.connect_material_property(n,'',u.MaterialProperty.MP_BASE_COLOR)
 r=lib.create_material_expression(m,u.MaterialExpressionConstant);r.set_editor_property('r',.95);lib.connect_material_property(r,'',u.MaterialProperty.MP_ROUGHNESS);lib.recompile_material(m);assets.save_loaded_asset(m);return m
mats={}
for n,c,t,k in [('M_ForestBark',(.12,.085,.055),'T_ForestBark',3),('M_NeedlesDeep',(.045,.085,.055),None,1),('M_Needles',(.085,.15,.08),None,1),('M_NeedlesTips',(.16,.22,.10),None,1),('M_ForestRock',(.23,.25,.22),'T_ForestStone',2),('M_Moss',(.12,.18,.065),'T_ForestMoss',2),('M_Birch',(.49,.48,.38),None,1),('M_Ground',(.1,.12,.06),'T_ForestMoss',65),('M_Path',(.2,.16,.1),'T_ForestSoil',2)]:mats[n]=material(n,c,t,k)
meshes={}
for name in ['SM_ForestPine1','SM_ForestPine2','SM_ForestBirch','SM_MossBoulder','SM_ForestFern']:
 opt=u.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH;opt.import_as_skeletal=False;opt.import_materials=False;opt.import_textures=False
 opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.auto_generate_collision=True;opt.static_mesh_import_data.normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
 mesh=imp(name+'.fbx',opt);assert mesh
 for i,slot in enumerate(mesh.get_editor_property('static_materials')):
  n=str(slot.get_editor_property('imported_material_slot_name'));assert n in mats,n;mesh.set_material(i,mats[n])
 assets.save_loaded_asset(mesh);meshes[name]=mesh
cube=assets.load_asset('/Engine/BasicShapes/Cube');cylinder=assets.load_asset('/Engine/BasicShapes/Cylinder');V=u.Vector;R=u.Rotator
def obj(label,mesh,loc,scale=(1,1,1),yaw=0,mat=None,collision=True):
 a=actors.spawn_actor_from_class(u.StaticMeshActor,V(*loc),R(yaw=yaw));a.set_actor_label('Forest / '+label);a.set_folder_path('Forest');c=a.static_mesh_component;c.set_static_mesh(mesh);a.set_actor_scale3d(V(*scale))
 if mat:c.set_material(0,mats[mat])
 if not collision:c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
 return a
def rock(label,loc,scale=(1,1,1),yaw=0):return obj(label,meshes['SM_MossBoulder'],loc,scale,yaw)
def path_y(x):return 320*math.sin((x-1900)/1150) if x>1900 else 0
for a in before:
 if a.get_actor_label()=='End wall':a.set_actor_hidden_in_game(True);a.set_actor_enable_collision(False);a.set_actor_label('Former end wall (disabled for forest exit)')
 if a.get_class().get_name()=='RetroPuzzleDirector':a.set_editor_property('exit_x',6900)
obj('Forest floor',cube,(5050,0,-35),(72,64,.7),mat='M_Ground')
for x in range(1600,8001,180):
 y=path_y(x);dy=path_y(x+90)-path_y(x-90);yaw=math.degrees(math.atan2(dy,180))
 obj('Earth trail',cube,(x,y,-1),(2.0,2.4,.06),yaw,mat='M_Path')
# Rocky threshold around a clear, level passage.
for x in [1590,1800,2010]:
 for s in [-1,1]:
  rock('Cave mouth side',(x,s*(260+(x-1590)*.15),140),(1.3,1.1,1.9),random.uniform(0,360))
 rock('Cave mouth crown',(x,0,430),(1.45,2.6,1.3),random.uniform(-15,15))
for s in [-1,1]:
 for y in range(650,3400,520):rock('Rock face',(1450,s*y,280+random.uniform(-40,60)),(4.0,3.6,4.2),random.uniform(-30,30))
rock('Cave roof hill',(1000,0,690),(5.4,4.8,2.7),0)
# Irregular tree groups keep the main trail free of trunks.
tree_count=0
for x in range(2050,8200,430):
 for y in range(-2850,3000,450):
  xx=x+random.uniform(-130,130);yy=y+random.uniform(-150,150)
  if abs(yy-path_y(xx))<330:continue
  if random.random()<.13:continue
  kind=random.choices(['SM_ForestPine1','SM_ForestPine2','SM_ForestBirch'],[6,4,1])[0];sc=random.uniform(.85,1.4)
  obj('Tree %03d'%tree_count,meshes[kind],(xx,yy,-3),(sc,sc,sc),random.uniform(0,360),collision=False)
  trunk=obj('Trunk collision',cylinder,(xx,yy,sc*240),(.40*sc,.40*sc,sc*4.8));trunk.set_actor_hidden_in_game(True);trunk.static_mesh_component.set_cast_shadow(False)
  tree_count+=1
for i in range(180):
 x=random.uniform(2080,7800);y=random.uniform(-2500,2500)
 if abs(y-path_y(x))<240:continue
 if i<42:rock('Mossy forest stone',(x,y,random.uniform(-30,10)),(random.uniform(.4,1.3),random.uniform(.4,1.2),random.uniform(.3,.85)),random.uniform(0,360))
 else:
  sc=random.uniform(.65,1.35);obj('Fern cluster',meshes['SM_ForestFern'],(x,y,2),(sc,sc,sc),random.uniform(0,360),collision=False)
# Boundary rocks prevent falling off the finite forest floor.
for x in range(1800,8600,700):
 for s in [-1,1]:rock('Forest boundary',(x,s*3080,180),(4.5,2.3,3.5),random.uniform(0,360))
for y in range(-2600,2900,650):rock('Distant ridge',(8550,y,220),(2.5,4.1,3.5),random.uniform(0,360))
# Diffuse cool daylight; the existing chamber remains sheltered by its roof.
sky=actors.spawn_actor_from_class(u.SkyAtmosphere,V());sky.set_actor_label('Forest / Overcast sky');sky.set_folder_path('Forest')
sun=actors.spawn_actor_from_class(u.DirectionalLight,V(4500,0,1800),R(pitch=-38,yaw=-35));sun.set_actor_label('Forest / Pale daylight');sun.set_folder_path('Forest');sun.get_component_by_class(u.DirectionalLightComponent).set_mobility(u.ComponentMobility.MOVABLE);sun.get_component_by_class(u.DirectionalLightComponent).set_intensity(2.0);sun.get_component_by_class(u.DirectionalLightComponent).set_light_color(u.LinearColor(.76,.85,.88,1));sun.get_component_by_class(u.DirectionalLightComponent).set_editor_property('atmosphere_sun_light',True)
ambient=actors.spawn_actor_from_class(u.SkyLight,V(4500,0,1000));ambient.set_actor_label('Forest / Soft sky fill');ambient.set_folder_path('Forest');ambient.get_component_by_class(u.SkyLightComponent).set_mobility(u.ComponentMobility.MOVABLE);ambient.get_component_by_class(u.SkyLightComponent).set_intensity(.6);ambient.get_component_by_class(u.SkyLightComponent).set_editor_property('real_time_capture',True)
fogs=[a for a in before if isinstance(a,u.ExponentialHeightFog)]
fog=fogs[0] if fogs else actors.spawn_actor_from_class(u.ExponentialHeightFog,V())
fog.set_actor_location(V(3000,0,0),False,True);fog.set_actor_label('Forest / Light woodland mist');f=fog.component
for k,v in [('fog_density',.012),('fog_height_falloff',.18),('fog_max_opacity',.68),('start_distance',350.0),('fog_inscattering_luminance',u.LinearColor(.37,.46,.43,1))]:f.set_editor_property(k,v)
f.set_editor_property('enable_volumetric_fog',True)
assert levels.save_current_level();assets.save_directory(ROOT)
report={'trees':tree_count,'actors':len(actors.get_all_level_actors()),'forest_start_x':2050,'finish_x':6900}
(WORK/'result.json').write_text(json.dumps(report,indent=2));u.log('FOREST_LEVEL_OK '+str(report))


