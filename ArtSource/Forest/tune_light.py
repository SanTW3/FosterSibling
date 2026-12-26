import unreal as u
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert levels.load_level('/Game/RetroPrototype/Maps/L_Prototype')
for a in actors.get_all_level_actors():
 if a.get_actor_label()=='Forest / Soft sky fill':
  c=a.get_component_by_class(u.SkyLightComponent)
  c.set_editor_property('real_time_capture',False)
  c.set_editor_property('source_type',u.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
  c.set_cubemap(u.load_asset('/Engine/MapTemplates/Sky/DaylightAmbientCubemap'))
  c.set_intensity(1.4)
 if a.get_actor_label()=='Forest / Pale daylight':
  c=a.get_component_by_class(u.DirectionalLightComponent)
  c.set_intensity(2.5)
  c.set_editor_property('light_source_angle',8.0)
 if a.get_actor_label()=='Forest / Light woodland mist':
  c=a.component
  c.set_editor_property('enable_volumetric_fog',False)
  c.set_editor_property('fog_density',.035)
  c.set_editor_property('fog_max_opacity',.70)
  c.set_editor_property('fog_inscattering_luminance',u.LinearColor(.22,.29,.26,1))
assert levels.save_current_level()
u.log('FOREST_LIGHT_TUNED')
