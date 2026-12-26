import unreal as u
root='/Game/RetroPrototype/Hero';tools=u.AssetToolsHelpers.get_asset_tools();lib=u.MaterialEditingLibrary
task=u.AssetImportTask();task.filename='C:/Rendevouz/SleeveArms/T_SleeveKnit.png';task.destination_path=root;task.automated=True;task.save=True;task.replace_existing=True;tools.import_asset_tasks([task]);tex=u.load_asset(root+'/T_SleeveKnit')
assert tex
def material(name,color,texture=None):
    m=u.load_asset(root+'/'+name) or tools.create_asset(name,root,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    if texture:
        node=lib.create_material_expression(m,u.MaterialExpressionTextureSample);node.set_editor_property('texture',texture);lib.connect_material_property(node,'RGB',u.MaterialProperty.MP_BASE_COLOR)
    else:
        node=lib.create_material_expression(m,u.MaterialExpressionConstant3Vector);node.set_editor_property('constant',u.LinearColor(*color,1));lib.connect_material_property(node,'',u.MaterialProperty.MP_BASE_COLOR)
    rough=lib.create_material_expression(m,u.MaterialExpressionConstant);rough.set_editor_property('r',.9);lib.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(m);u.EditorAssetLibrary.save_loaded_asset(m);return m
mats=[material('M_SleeveKnit',(0,0,0),tex),material('M_SleeveCuff',(.055,.065,.08)),material('M_WarmMitten',(.83,.53,.12))]
for name in ['SM_StickArmLeft','SM_StickArmRight']:
    opt=u.FbxImportUI();opt.automated_import_should_detect_type=False;opt.mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH;opt.import_as_skeletal=False;opt.import_materials=False;opt.import_textures=False
    opt.static_mesh_import_data.combine_meshes=True;opt.static_mesh_import_data.auto_generate_collision=False;opt.static_mesh_import_data.normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS_AND_TANGENTS
    t=u.AssetImportTask();t.filename='C:/Rendevouz/SleeveArms/'+name+'.fbx';t.destination_path=root;t.destination_name=name;t.automated=True;t.replace_existing=True;t.save=True;t.options=opt;t.factory=u.FbxFactory();tools.import_asset_tasks([t])
    mesh=u.load_asset(root+'/'+name);assert mesh
    for i,slot in enumerate(mesh.get_editor_property('static_materials')):
        slotname=str(slot.get_editor_property('imported_material_slot_name'))
        match=next((m for m in mats if m.get_name()==slotname),None);assert match,slotname
        mesh.set_material(i,match)
    u.EditorAssetLibrary.save_loaded_asset(mesh)
u.log('SLEEVE_ARMS_IMPORTED_OK')
