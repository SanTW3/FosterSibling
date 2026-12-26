import unreal as u
lv=u.get_editor_subsystem(u.LevelEditorSubsystem);ed=u.get_editor_subsystem(u.EditorActorSubsystem);assert lv.load_level('/Game/RetroPrototype/Maps/L_Prototype')
for a in ed.get_all_level_actors():
 if a.get_actor_label()=='Forest / Organic rock entrance':a.set_actor_scale3d(u.Vector(1,1.4,1))
 if a.get_class().get_name()=='RetroPuzzleDirector':a.set_editor_property('exit_x',6900.0);a.set_editor_property('end_at_exit',False)
 for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
  if c.static_mesh and c.static_mesh.get_name().startswith('SM_LifeGrass'):c.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
for name in ['FT_Grass0','FT_Grass1']:
 ft=u.load_asset('/Game/RetroPrototype/ForestLife/'+name);b=ft.get_editor_property('body_instance');b.set_editor_property('collision_profile_name','NoCollision');b.set_editor_property('collision_enabled',u.CollisionEnabled.NO_COLLISION);ft.set_editor_property('body_instance',b);assert u.EditorAssetLibrary.save_loaded_asset(ft)
assert lv.save_current_level();u.log('FREE_FOREST_READY')
