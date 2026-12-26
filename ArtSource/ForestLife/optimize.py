import unreal as u
A=u.EditorAssetLibrary;L=u.MaterialEditingLibrary
root='/Game/RetroPrototype/ForestLife/'
sub=u.get_editor_subsystem(u.StaticMeshEditorSubsystem)
paths=[root+n for n in ['SM_LifeOak','SM_LifeBirch','SM_LifeRowan','SM_LifeWillow','SM_LifeMossRock','SM_LifeTrunkMoss']]
paths+=['/Game/RetroPrototype/Forest/'+n for n in ['SM_ForestPine1','SM_ForestPine2','SM_ForestBirch','SM_MossBoulder']]
for path in paths:
 mesh=u.load_asset(path);s=mesh.get_editor_property('nanite_settings');s.set_editor_property('enabled',True);s.set_editor_property('shape_preservation',u.NaniteShapePreservation.PRESERVE_AREA);mesh.set_editor_property('nanite_settings',s);A.save_loaded_asset(mesh)
 for slot in mesh.get_editor_property('static_materials'):
  mat=slot.get_editor_property('material_interface')
  if isinstance(mat,u.Material):
   mat.set_editor_property('used_with_nanite',True)
   if mat.get_name()=='M_LifeLeaves':mat.set_editor_property('max_world_position_offset_displacement',6.0)
   L.recompile_material(mat);assert A.save_loaded_asset(mat),'Close the game/editor before saving materials.'
m=u.load_asset(root+'M_LifeBirch')
L.delete_all_material_expressions(m)
sample=L.create_material_expression(m,u.MaterialExpressionTextureSample);sample.texture=u.load_asset(root+'tree_bark_03_diff_2k')
uv=L.create_material_expression(m,u.MaterialExpressionTextureCoordinate);uv.u_tiling=1;uv.v_tiling=3;assert L.connect_material_expressions(uv,'',sample,'UVs')
c=L.create_material_expression(m,u.MaterialExpressionCustom);i=u.CustomInput();i.set_editor_property('input_name','B');c.set_editor_property('inputs',[i]);c.set_editor_property('code','float g=dot(B,float3(.3,.59,.11)); return lerp(B,float3(g,g,g)*float3(1.12,1.10,1.02),.8)*1.75;');c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
assert L.connect_material_expressions(sample,'RGB',c,'B');assert L.connect_material_property(c,'',u.MaterialProperty.MP_BASE_COLOR)
for suffix,property,sampler in [('nor_dx',u.MaterialProperty.MP_NORMAL,u.MaterialSamplerType.SAMPLERTYPE_NORMAL),('rough',u.MaterialProperty.MP_ROUGHNESS,u.MaterialSamplerType.SAMPLERTYPE_MASKS)]:
 n=L.create_material_expression(m,u.MaterialExpressionTextureSample);n.texture=u.load_asset(root+'tree_bark_03_'+suffix+'_1k');n.sampler_type=sampler;assert L.connect_material_expressions(uv,'',n,'UVs');assert L.connect_material_property(n,'RGB' if suffix=='nor_dx' else 'R',property)
L.recompile_material(m);A.save_loaded_asset(m)
levels=u.get_editor_subsystem(u.LevelEditorSubsystem);assert levels.load_level('/Game/RetroPrototype/Maps/L_Prototype')
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
 label=a.get_actor_label()
 if not isinstance(a,u.StaticMeshActor):continue
 c=a.static_mesh_component
 if label.startswith('Forest / Tree '):c.set_world_position_offset_disable_distance(2500)
 if label.startswith(('Forest / Fern cluster','ForestLife / Trunk moss','ForestLife / Fallen branch')):c.set_cast_shadow(False)
assert levels.save_current_level()
u.log('FOREST_OPTIMIZED')
