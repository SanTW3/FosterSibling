import unreal as u
lv=u.get_editor_subsystem(u.LevelEditorSubsystem);ed=u.get_editor_subsystem(u.EditorActorSubsystem);assert lv.load_level('/Game/RetroPrototype/Maps/L_Prototype')
t=u.AssetImportTask();t.filename='C:/Rendevouz/OrganicEntry/SM_OrganicEntry.fbx';t.destination_path='/Game/RetroPrototype/ForestLife';t.automated=True;t.save=True
o=u.FbxImportUI();o.automated_import_should_detect_type=False;o.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH;o.import_materials=False;o.import_textures=False;o.static_mesh_import_data.auto_generate_collision=False;t.options=o;t.factory=u.FbxFactory();u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t])
m=u.load_asset('/Game/RetroPrototype/ForestLife/SM_OrganicEntry');m.set_material(0,u.load_asset('/Game/RetroPrototype/ForestLife/M_LifeRock'));b=m.get_editor_property('body_setup');b.set_editor_property('collision_trace_flag',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE);u.EditorAssetLibrary.save_loaded_asset(m)
for a in ed.get_all_level_actors():
 label=a.get_actor_label()
 if label.startswith('Forest / Cave '):a.set_actor_hidden_in_game(True);a.set_actor_enable_collision(False);a.set_actor_location(a.get_actor_location()+u.Vector(0,0,-5000),False,True)
 if a.get_class().get_name()=='RetroPuzzleDirector':a.set_editor_property('exit_x',100000000.0)
a=ed.spawn_actor_from_class(u.StaticMeshActor,u.Vector());a.set_actor_label('Forest / Organic rock entrance');a.set_folder_path('Forest');a.static_mesh_component.set_static_mesh(m)
assert lv.save_current_level();u.log('ORGANIC_ENTRY_SAVED')
