import unreal as u
levels=u.get_editor_subsystem(u.LevelEditorSubsystem);actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/RetroPrototype/Maps/L_Prototype')
root='/Game/RetroPrototype/Forest/'
for name in ['T_ForestMoss','T_ForestSoil']:
 t=u.load_asset(root+name);t.set_editor_property('filter',u.TextureFilter.TF_TRILINEAR);u.EditorAssetLibrary.save_loaded_asset(t)
mesh=u.load_asset(root+'SM_MossBoulder')
for s in [-1,1]:
 label='Forest / Cave arch shoulder '+str(s)
 if not any(a.get_actor_label()==label for a in actors.get_all_level_actors()):
  a=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(1750,s*240,370),u.Rotator(yaw=s*15))
  a.set_actor_label(label);a.set_folder_path('Forest');a.static_mesh_component.set_static_mesh(mesh);a.set_actor_scale3d(u.Vector(2.3,1.3,1.5))
assert levels.save_current_level()
u.log('FOREST_SCENE_FINISHED')
