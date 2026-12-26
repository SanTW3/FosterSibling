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

u.log('FOREST_MATERIALS_FIXED')
