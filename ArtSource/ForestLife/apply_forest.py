import unreal as u, math, random, json
from pathlib import Path
W=Path('C:/Rendevouz/ForestLife');ROOT='/Game/RetroPrototype/ForestLife';OLD='/Game/RetroPrototype/Forest';random.seed(624)
A=u.EditorAssetLibrary;T=u.AssetToolsHelpers.get_asset_tools();L=u.MaterialEditingLibrary
levels=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/RetroPrototype/Maps/L_Prototype')
def imp(path,opt=None):
 name=path.stem
 if A.does_asset_exist(ROOT+'/'+name):return A.load_asset(ROOT+'/'+name)
 t=u.AssetImportTask();t.filename=str(path);t.destination_path=ROOT;t.destination_name=name;t.automated=True;t.save=True
 if opt:t.options=opt;t.factory=u.FbxFactory()
 T.import_asset_tasks([t]);a=A.load_asset(ROOT+'/'+name);assert a,str(path);return a
tex={}
for p in (W/'Textures').glob('*.jpg'):
 t=imp(p);t.set_editor_property('filter',u.TextureFilter.TF_DEFAULT)
 if '_nor_dx_' in p.name:t.set_editor_property('srgb',False);t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
 if '_rough_' in p.name:t.set_editor_property('srgb',False);t.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_MASKS)
 A.save_loaded_asset(t);tex[p.stem]=t
def node(m,cls,**props):
 n=L.create_material_expression(m,cls)
 for k,v in props.items():n.set_editor_property(k,v)
 return n
def link(a,out,b,p):assert L.connect_material_expressions(a,out,b,p)
def prop(a,out,p):assert L.connect_material_property(a,out,p)
def scalar(m,value):return node(m,u.MaterialExpressionConstant,r=value)
def vector(m,c):return node(m,u.MaterialExpressionConstant3Vector,constant=u.LinearColor(*c,1))
def custom(m,code,inputs,output=u.CustomMaterialOutputType.CMOT_FLOAT3):
 ci=[]
 for k in inputs:
  item=u.CustomInput();item.set_editor_property('input_name',k);ci.append(item)
 c=node(m,u.MaterialExpressionCustom,code=code,output_type=output,inputs=ci)
 for k,(n,out) in inputs.items():link(n,out,c,k)
 return c
def material(name,folder=ROOT):
 m=A.load_asset(folder+'/'+name) if A.does_asset_exist(folder+'/'+name) else T.create_asset(name,folder,u.Material,u.MaterialFactoryNew());L.delete_all_material_expressions(m);return m
def finish(m):L.recompile_material(m);A.save_loaded_asset(m);return m
def pbr(name,source,tiling=(1,1),world=False,folder=ROOT,tint=None):
 m=material(name,folder)
 if world:
  pos=node(m,u.MaterialExpressionWorldPosition);uv=custom(m,'return P.xy / 200.0;',{'P':(pos,'')},u.CustomMaterialOutputType.CMOT_FLOAT2)
 else:uv=node(m,u.MaterialExpressionTextureCoordinate,u_tiling=tiling[0],v_tiling=tiling[1])
 for suf,res,p in [('diff','2k',u.MaterialProperty.MP_BASE_COLOR),('nor_dx','1k',u.MaterialProperty.MP_NORMAL),('rough','1k',u.MaterialProperty.MP_ROUGHNESS)]:
  sample=node(m,u.MaterialExpressionTextureSample,texture=tex[source+'_'+suf+'_'+res]);link(uv,'',sample,'UVs')
  if suf=='nor_dx':sample.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
  if suf=='rough':sample.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_MASKS)
  if suf=='diff' and tint:
   mul=node(m,u.MaterialExpressionMultiply);link(sample,'RGB',mul,'A');link(vector(m,tint),'',mul,'B');prop(mul,'',p)
  else:prop(sample,'R' if suf=='rough' else 'RGB',p)
 return finish(m)
mats={}
for name,src,scale,tint in [('M_LifeBark','tree_bark_03',(1,4),None),('M_LifeRock','mossy_rock',(2,2),None),('M_LifeMoss','moss_wood',(2,2),(.48,.78,.25))]:mats[name]=pbr(name,src,scale,tint=tint)
# Replace the previous flat procedural materials used by the existing landscape.
pbr('M_Ground','forrest_ground_01',world=True,folder=OLD)
pbr('M_Path','forest_ground_04',world=True,folder=OLD)
pbr('M_ForestBark','tree_bark_03',(2,5),folder=OLD)
pbr('M_ForestRock','mossy_rock',(3,3),folder=OLD)
pbr('M_Moss','moss_wood',(3,3),folder=OLD,tint=(.5,.8,.3))
# White bark with dark lenticels, retaining the photographic micro-relief.
m=mats['M_LifeBirch']=pbr('M_LifeBirch','tree_bark_03',(1,5))
uv=node(m,u.MaterialExpressionTextureCoordinate);b=custom(m,'float band=step(.88,sin(UV.y*190+sin(UV.x*63)*2)); float age=.5+.5*sin(UV.y*38+UV.x*17); return lerp(float3(.55,.55,.46)*( .8+.2*age),float3(.045,.039,.03),band);',{'UV':(uv,'')});prop(b,'',u.MaterialProperty.MP_BASE_COLOR);finish(m)
for name,is_grass in [('M_LifeGrass',True),('M_LifeLeaves',False)]:
 m=material(name);m.set_editor_property('two_sided',True);m.set_editor_property('used_with_instanced_static_meshes',True)
 uv=node(m,u.MaterialExpressionTextureCoordinate);pos=node(m,u.MaterialExpressionWorldPosition);time=node(m,u.MaterialExpressionTime)
 code=('float vein=.80+.20*cos(UV.x*60); float shade=.9+.1*sin(P.x*.019+P.y*.02); return lerp(float3(.027,.055,.012),float3(.20,.31,.065),(1-UV.y))*vein*shade;' if is_grass else 'float mid=1-saturate(abs(UV.x-.5)*20); float veins=pow(abs(sin((UV.y+abs(UV.x-.5)*.9)*90)),14); float v=.8+.2*sin(P.x*.13+P.z*.07); return (float3(.09,.20,.025)+float3(.05,.055,.008)*(mid+veins*.4))*v;')
 color=custom(m,code,{'UV':(uv,''),'P':(pos,'')});prop(color,'',u.MaterialProperty.MP_BASE_COLOR);prop(scalar(m,.72),'',u.MaterialProperty.MP_ROUGHNESS)
 # A little transmitted ambient light keeps foliage readable in deep shadows.
 e=node(m,u.MaterialExpressionMultiply);link(color,'',e,'A');link(scalar(m,.10),'',e,'B');prop(e,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
 strength=node(m,u.MaterialExpressionScalarParameter,parameter_name='WindStrength',default_value=1.0)
 wind=custom(m,'float phase=dot(P.xy,float2(.007,.011)); float gust=.65+.35*sin(T*.7+phase*.2); float mask='+('(1-UV.y)*(1-UV.y)' if is_grass else '1.0')+'; return S*mask*gust*float3(sin(T*1.9+phase)*'+('7.0' if is_grass else '2.8')+'+sin(T*3.1+phase)*1.2,cos(T*1.5+phase)*3.0,0);',{'UV':(uv,''),'P':(pos,''),'T':(time,''),'S':(strength,'')});prop(wind,'',u.MaterialProperty.MP_WORLD_POSITION_OFFSET)
 mats[name]=finish(m)
meshes={}
for p in W.glob('SM_*.fbx'):
 o=u.FbxImportUI();o.automated_import_should_detect_type=False;o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH;o.import_as_skeletal=False;o.import_materials=False;o.import_textures=False;o.static_mesh_import_data.combine_meshes=True;o.static_mesh_import_data.auto_generate_collision=True;o.static_mesh_import_data.normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
 mesh=imp(p,o)
 for i,s in enumerate(mesh.get_editor_property('static_materials')):
  name=str(s.get_editor_property('imported_material_slot_name'));assert name in mats,name;mesh.set_material(i,mats[name])
 A.save_loaded_asset(mesh);meshes[p.stem]=mesh
existing=list(actors.get_all_level_actors());trees=[a for a in existing if a.get_actor_label().startswith('Forest / Tree ')]
counts={};V=u.Vector
def obj(label,mesh,loc,scale=(1,1,1),yaw=0):
 a=actors.spawn_actor_from_class(u.StaticMeshActor,V(*loc),u.Rotator(yaw=yaw));a.set_actor_label('ForestLife / '+label);a.set_folder_path('ForestLife');a.static_mesh_component.set_static_mesh(mesh);a.set_actor_scale3d(V(*scale));a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION);return a
assert not any(a.get_actor_label().startswith('ForestLife /') for a in existing),'Already applied; restore backup before regeneration'
for i,a in enumerate(trees):
 kind=['Oak','Birch','Rowan','Willow',None,None][i%6]
 if kind:
  a.static_mesh_component.set_static_mesh(meshes['SM_Life'+kind]);counts[kind]=counts.get(kind,0)+1
 else:
  p=a.get_actor_location();s=a.get_actor_scale3d();obj('Trunk moss',meshes['SM_LifeTrunkMoss'],(p.x,p.y,p.z),(s.x,s.y,s.z),a.get_actor_rotation().yaw)
for a in existing:
 if isinstance(a,u.StaticMeshActor) and a.get_actor_label().startswith('Forest /'):
  sm=a.static_mesh_component.static_mesh
  if sm and sm.get_name()=='SM_MossBoulder':a.static_mesh_component.set_static_mesh(meshes['SM_LifeMossRock'])
def py(x):return 320*math.sin((x-1900)/1150) if x>1900 else 0
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
grass_count=0
for variant in range(2):
 ft=T.create_asset('FT_Grass'+str(variant),ROOT,u.FoliageType_InstancedStaticMesh,u.FoliageType_InstancedStaticMeshFactory());ft.set_editor_property('mesh',meshes['SM_LifeGrass'+str(variant)]);ft.set_editor_property('cull_distance',u.Int32Interval(min=3500,max=5500));ft.set_editor_property('cast_shadow',False);ft.set_editor_property('evaluate_world_position_offset',True)
 transforms=[]
 for i in range(3100):
  x=random.uniform(2050,8200);y=random.uniform(-2850,2850)
  if abs(y-py(x))<150:continue
  # Patchy clearings: avoid a perfectly uniform carpet.
  if math.sin(x*.004)*math.cos(y*.005)>.55 and random.random()<.7:continue
  s=random.uniform(.7,1.4);transforms.append(u.Transform(location=V(x,y,1),rotation=u.Rotator(yaw=random.uniform(0,360)),scale=V(s,s,s)))
 u.InstancedFoliageActor.add_instances(world,ft,transforms);grass_count+=len(transforms);A.save_loaded_asset(ft)
for i in range(35):
 x=random.uniform(2200,7900);y=random.uniform(-2600,2600)
 if abs(y-py(x))>270:obj('Fallen branch',meshes['SM_LifeDeadwood'],(x,y,0),yaw=random.uniform(0,360))
assert levels.save_current_level();A.save_directory(ROOT)
report={'tree_species_added':counts,'grass_clumps':grass_count,'textures':len(tex),'raised_moss':True}
(W/'result.json').write_text(json.dumps(report,indent=2));u.log('FOREST_LIFE_OK '+str(report))
