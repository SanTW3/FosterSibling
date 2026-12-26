import unreal as u
A=u.EditorAssetLibrary;L=u.MaterialEditingLibrary
for folder in ['/Game/RetroPrototype/ForestLife','/Game/RetroPrototype/Forest']:
 for path in A.list_assets(folder,recursive=False):
  a=u.load_asset(path)
  if isinstance(a,u.Material) and a.get_name() not in ['M_Ground','M_Path','M_LifeGrass']:
   a.set_editor_property('used_with_nanite',True)
   if a.get_name()=='M_LifeLeaves':a.set_editor_property('max_world_position_offset_displacement',6.0)
   L.recompile_material(a);assert A.save_loaded_asset(a),'Could not save '+path+'; close the game/editor and retry.'
u.log('NANITE_MATERIALS_READY')
