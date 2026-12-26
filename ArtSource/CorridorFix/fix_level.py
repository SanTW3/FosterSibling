import unreal as u,json
from pathlib import Path
lv=u.get_editor_subsystem(u.LevelEditorSubsystem);ed=u.get_editor_subsystem(u.EditorActorSubsystem);assert lv.load_level('/Game/RetroPrototype/Maps/L_Prototype')
V=u.Vector;report=[];actors=list(ed.get_all_level_actors())
cube=u.load_asset('/Engine/BasicShapes/Cube');iron=u.load_asset('/Game/RetroPrototype/Materials/M_Iron')
if not iron:
 iron=next(a.static_mesh_component.get_material(0) for a in actors if isinstance(a,u.StaticMeshActor) and 'iron band' in a.get_actor_label())
def fixture(name,p,scale):
 a=next((a for a in actors if a.get_actor_label()==name),None) or ed.spawn_actor_from_class(u.StaticMeshActor,V(*p))
 a.set_actor_label(name);a.set_folder_path('Passage fixtures');a.set_actor_location(V(*p),False,True);a.set_actor_scale3d(V(*scale));a.static_mesh_component.set_static_mesh(cube);a.static_mesh_component.set_material(0,iron);a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
for a in actors:
 label=a.get_actor_label();p=a.get_actor_location()
 if label.startswith('Former end wall'):
  a.set_actor_hidden_in_game(True);a.set_actor_enable_collision(False);a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION);a.set_actor_location(V(1650,0,-2000),False,True)
 if label.startswith('Forest /') and any(s in label for s in ['Cave mouth','Cave roof','Cave arch','Rock face']):
  c,e=a.get_actor_bounds(False);old=[p.x,p.y,p.z]
  if 'crown' in label or 'roof' in label:
   p.z+=max(0,410-(c.z-e.z))
  else:
   sign=1 if p.y>=0 else -1
   # Keep the entire rendered and collision bounding box outside the passage.
   inner=sign*c.y-e.y;p.y+=sign*max(0,200-inner)
  a.set_actor_location(p,False,True);report.append({'actor':label,'before':old,'after':[p.x,p.y,p.z]})
 if label.startswith('Blue votive'):
  a.set_actor_location(V(p.x,128,190),False,True);a.static_mesh_component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
  fixture('Passage lamp backplate '+str(int(p.x)),(p.x,139,190),(.26,.06,.48))
  fixture('Passage lamp bracket '+str(int(p.x)),(p.x,131,173),(.20,.20,.05))
 if label.startswith('Blue passage glow'):a.set_actor_location(V(p.x,108,190),False,True)
assert lv.save_current_level();Path('C:/Rendevouz/CorridorFix/layout.json').write_text(json.dumps(report,indent=2));u.log('CORRIDOR_LAYOUT_FIXED')
