"""Run with UnrealEditor -run=pythonscript. Build the two small, portable game materials."""
import unreal as ue

library = ue.MaterialEditingLibrary
assets = ue.AssetToolsHelpers.get_asset_tools()
folder = '/Game/Art'

def material(name, light):
    path = folder + '/' + name
    mat = ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset(name, folder, ue.Material, ue.MaterialFactoryNew())
    library.delete_all_material_expressions(mat)
    mat.set_editor_property('two_sided', True)
    mat.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)
    if light:
        mat.set_editor_property('blend_mode', ue.BlendMode.BLEND_ADDITIVE)
        mat.set_editor_property('translucency_pass', ue.MaterialTranslucencyPass.MTP_BEFORE_DOF)
    def node(cls,x,y):
        return library.create_material_expression(mat, cls, x,y)
    colour = node(ue.MaterialExpressionVertexColor, -820, -140)
    params = node(ue.MaterialExpressionTextureCoordinate, -820, 100)
    coords = node(ue.MaterialExpressionTextureCoordinate, -820, 300)
    coords.set_editor_property('coordinate_index', 1)
    depth = node(ue.MaterialExpressionPixelDepth, -820, 500)
    custom = node(ue.MaterialExpressionCustom, -405, 60)
    fields = {'Ink':colour, 'Paint':params, 'Coords':coords, 'DepthCm':depth}
    if not light:
        travel = node(ue.MaterialExpressionScalarParameter, -820, 730)
        travel.set_editor_property('parameter_name','StreetPass')
        fields['StreetPass']=travel
    names=[]
    for key in fields:
        slot = ue.CustomInput()
        slot.set_editor_property('input_name',key)
        names.append(slot)
    custom.set_editor_property('inputs', names)
    custom.set_editor_property('output_type',ue.CustomMaterialOutputType.CMOT_FLOAT3)
    code = '''
float3 rgb = pow(max((Ink.rgb + 0.055) / 1.055,0.0),2.4) * Paint.x;
float air = smoothstep(3000., 76000., DepthCm) * saturate(Paint.y);
'''
    if light:
        code += '''
float2 q = Coords * 2.0 - 1.0;
float r = length(q);
float flare = saturate(1.0 - r);
return rgb * flare * flare * (0.18 + 0.82 * exp(-6.5 * r * r)) * (1.-air);
'''
    else:
        code += '''
// Hand-cut planes of light moving over the rear screen and side panels.
// The CPU advances the reflection in discrete animation exposures along the road.
if (Paint.y < -0.5) {
    float pass = frac((StreetPass + 2.0) / 24.);
    float sweep = pass*2.35 - .55;
    float light = 1. - smoothstep(.14,.41,abs(pass-.52));
    float2 q = Coords;
    if (Paint.y > -1.5) {
        float rain = q.x+.39*q.y-sweep;
        float strip = step(.02,rain)*step(rain,.109)*step(.74,q.y);
        strip += step(.13,rain)*step(rain,.146)*step(.59,q.y);
        float rim = step(.91,q.y)*step(-.21,rain)*step(rain,.26);
        float cloud = step(.69, q.y-.08*q.x) * step(q.x,.64-.12*q.y);
        rgb += float3(.011,.015,.029)*cloud;
        rgb += float3(.145,.131,.119)*strip + float3(.032,.04,.067)*rim;
    } else {
        float wash = step(.41,q.y+.59*q.x)*step(q.y,.93);
        rgb *= .88+light*.76;
        rgb += float3(.033,.025,.035)*wash*light;
    }
}
// Facade coordinates are in bays and floors. Keep windows legible at a distance.
if (Paint.y > 1.5) {
    float seed = Paint.y;
    float2 cell = floor(Coords);
    float2 brush = sin(Coords.yx*13.2+seed)*.015 + sin(Coords.yx*6.4)*.014;
    float2 edge = abs(frac(Coords)-0.5+brush);
    float2 aa = clamp(fwidth(Coords)*0.55, 0.008, 0.45);
    float row = frac(sin(dot(float2(cell.y, seed),float2(41.8, 91.33)))*2481.57);
    float bulb = frac(sin(dot(cell+seed, float2(8.42, 52.93)))*4417.48);
    float tint = frac(seed*7.93);
    float2 size = float2(0.23+frac(seed*4.62)*0.19, 0.235+frac(seed*3.54)*0.115);
    size *= .80 + .32*bulb;
    float2 pane = 1.0 - smoothstep(size-aa, size+aa, edge);
    float3 glass = lerp(float3(0.51,0.72,0.88),float3(1.,0.84,0.67),tint*0.7+bulb*0.3);
    float on = step(0.278+frac(seed*1.27)*0.382, row*0.64+bulb*0.36);
    float brightness = lerp(0.002+0.013*bulb, 0.36+0.87*bulb*bulb, on);
    rgb += glass * pane.x * pane.y * brightness * Paint.x;
    rgb *= 1.0 - 0.36 * step(0.445,edge.y);
}
return lerp(rgb, float3(0.037, 0.046, 0.085), air * 0.99);
'''
    custom.set_editor_property('code',code)
    for key,value in fields.items():
        assert library.connect_material_expressions(value,'',custom,key), key
    assert library.connect_material_property(custom, '', ue.MaterialProperty.MP_EMISSIVE_COLOR)
    library.recompile_material(mat)
    assert ue.EditorAssetLibrary.save_loaded_asset(mat,False)
    ue.log('BUILT ' + path)

material('M_Ink',False)
material('M_Halo',True)

def finish_print():
    import os
    path=folder+'/M_CelTransfer'
    mat=ue.load_asset(path) if ue.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('M_CelTransfer',folder,ue.Material,ue.MaterialFactoryNew())
    library.delete_all_material_expressions(mat)
    mat.set_editor_property('material_domain',ue.MaterialDomain.MD_POST_PROCESS)
    mat.set_editor_property('blendable_location',ue.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
    scene=library.create_material_expression(mat,ue.MaterialExpressionSceneTexture,-890,-120)
    scene.set_editor_property('scene_texture_id',ue.SceneTextureId.PPI_POST_PROCESS_INPUT0)
    depth=library.create_material_expression(mat,ue.MaterialExpressionSceneTexture,-890,110)
    depth.set_editor_property('scene_texture_id',ue.SceneTextureId.PPI_SCENE_DEPTH)
    node=library.create_material_expression(mat,ue.MaterialExpressionCustom,-385,40)
    fields={'OriginalPrint':scene, 'DepthInk':depth}
    inputs=[]
    for key in fields:
        slot=ue.CustomInput()
        slot.set_editor_property('input_name', key)
        inputs.append(slot)
    node.set_editor_property('inputs',inputs)
    node.set_editor_property('output_type',ue.CustomMaterialOutputType.CMOT_FLOAT3)
    with open(os.path.join(os.path.dirname(__file__),'CelTransfer.ush')) as f:
        node.set_editor_property('code', f.read())
    for key,item in fields.items():
        assert library.connect_material_expressions(item,'',node,key)
    assert library.connect_material_property(node,'',ue.MaterialProperty.MP_EMISSIVE_COLOR)
    library.recompile_material(mat)
    assert ue.EditorAssetLibrary.save_loaded_asset(mat,False)
    ue.log('BUILT '+path)

finish_print()
