"""Execute with Unreal Python after build_meshes.py from the Test1 project."""
import unreal as u
from pathlib import Path
ed=u.MaterialEditingLibrary
lib=u.EditorAssetLibrary
assets=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/Environment/Ravine'
sources=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'ArtPass'

def finish(obj):
    if not lib.save_loaded_asset(obj, False):
        raise RuntimeError(obj.get_name())

def make(name,body,roughness,leaves=False,textures=()):
    path=folder+'/'+name
    m=u.load_asset(path) if lib.does_asset_exist(path) else assets.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    if ed.get_num_material_expressions(m): raise RuntimeError("Already authored "+path)
    m.set_editor_property('used_with_instanced_static_meshes',True)
    m.set_editor_property('used_with_nanite',True)
    m.set_editor_property('two_sided',leaves)
    c=ed.create_material_expression(m,u.MaterialExpressionCustom,-320,-40)
    inputs=[]
    for label in ['Pos','Paint','N',*textures]:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',label)
        inputs.append(pin)
    c.set_editor_property('inputs',inputs)
    c.set_editor_property('code',"""
struct Field {
    float hash(float2 p) {
        float3 a=frac(p.xyx*float3(.1031,.1030,.0973));
        a+=dot(a,a.yzx+33.33);
        return frac((a.x+a.y)*a.z);
    }
    float noise(float2 p) {
        float2 f=frac(p), a=floor(p);
        f=f*f*(3.-2.*f);
        return lerp(lerp(hash(a),hash(a+float2(1,0)),f.x),
            lerp(hash(a+float2(0,1)),hash(a+1.),f.x),f.y);
    }
};
Field F;
float2 p=Pos.xy+Pos.z*float2(.412,.679);
""" +body)
    for j,(label,kind) in enumerate([('Pos',u.MaterialExpressionWorldPosition),('Paint',u.MaterialExpressionVertexColor),('N',u.MaterialExpressionVertexNormalWS)]):
        a=ed.create_material_expression(m,kind,-680,-250+j*205)
        assert ed.connect_material_expressions(a,'',c,label)
    for j,label in enumerate(textures):
        a=ed.create_material_expression(m,u.MaterialExpressionTextureObject,-1060,j*225)
        a.set_editor_property('texture',u.load_asset(folder+'/T_Nock'+label))
        a.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL if label.endswith('N') else u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        assert ed.connect_material_expressions(a,'',c,label)
    assert ed.connect_material_property(c,'',u.MaterialProperty.MP_BASE_COLOR)
    r=ed.create_material_expression(m,u.MaterialExpressionConstant,-240,210)
    r.set_editor_property('r',roughness)
    ed.connect_material_property(r,'',u.MaterialProperty.MP_ROUGHNESS)
    ed.recompile_material(m)
    finish(m)
    return m

def textures():
    for f in sources.glob('T_Nock*.jpg'):
        path=folder+'/'+f.stem
        if lib.does_asset_exist(path): continue
        task=u.AssetImportTask()
        task.filename=str(f)
        task.destination_path=folder
        task.automated=True
        assets.import_asset_tasks([task])
        tex=task.get_objects()[0]
        if f.stem.endswith('N'):
            tex.set_editor_property('srgb',False)
            tex.set_editor_property('compression_settings',u.TextureCompressionSettings.TC_NORMALMAP)
        finish(tex)

def surfaces():
    terrain=make('M_NockLoam',"""
float g=F.noise(p*.004), n=F.noise(p*.029), f=F.noise(p*.25);
float3 soil=lerp(float3(.063,.035,.020),float3(.245,.167,.083),g*.52+n*.48);
float3 moss=lerp(float3(.034,.059,.019),float3(.161,.184,.061),n);
float3 rock=lerp(float3(.061,.063,.058),float3(.198,.193,.171),g);
float3 c=lerp(soil,moss,smoothstep(.34,.72,Paint.b*.42+g*.46+n*.22+f*.1));
c=lerp(c,rock,saturate(Paint.g + smoothstep(.78,.95,n*.7+f*.3)));
c=lerp(c,soil*.7,Paint.r*.66);
float3 litter=Texture2DSample(Loam,LoamSampler,Pos.xy/320.).rgb;
float3 steep=Texture2DSample(Stone,StoneSampler,p/475.).rgb;
float3 base=litter*lerp(float3(.81,.76,.63),float3(.59,.85,.46),smoothstep(.35,.83,Paint.b+g*.53-.23));
return lerp(base,steep*.78,saturate(Paint.g+Paint.r*.56))*(.54+c*3.2);
""",.89,textures=('Loam','Stone'))
    coord=ed.create_material_expression(terrain,u.MaterialExpressionTextureCoordinate,-760,470)
    coord.set_editor_property('u_tiling',1.25)
    coord.set_editor_property('v_tiling',1.25)
    ns=[]
    for i,t in enumerate(('LoamN','StoneN')):
        node=ed.create_material_expression(terrain,u.MaterialExpressionTextureSample,-470,470+i*370)
        node.set_editor_property('texture',u.load_asset(folder+'/T_Nock'+t))
        node.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        ed.connect_material_expressions(coord,'',node,'UVs')
        ns.append(node)
    mix=ed.create_material_expression(terrain,u.MaterialExpressionLinearInterpolate,-120,530)
    mask=ed.create_material_expression(terrain,u.MaterialExpressionVertexColor,-475,1260)
    ed.connect_material_expressions(ns[0],'RGB',mix,'A')
    ed.connect_material_expressions(ns[1],'RGB',mix,'B')
    ed.connect_material_expressions(mask,'G',mix,'Alpha')
    ed.connect_material_property(mix,'',u.MaterialProperty.MP_NORMAL)
    ed.recompile_material(terrain)
    finish(terrain)
    make('M_NockStone',"""
float g=F.noise(p*.007), n=F.noise(p*.049), f=F.noise(p*.34);
float streak=F.noise(float2(p.x*.016,Pos.z*.12+g*4.));
float3 c=lerp(float3(.056,.063,.071),float3(.235,.223,.202),g*.6+n*.4);
c=lerp(c,float3(.067,.094,.036),smoothstep(.77,1.05,N.z*.48+.42*n+g*.3));
float3 r=Texture2DSample(Stone,StoneSampler,p/265.).rgb;
return r*c*(3.5+2.*streak);
""",.88,textures=('Stone',))
    make('M_NockBark',"""
float2 t=Pos.xy+Pos.z*.012;
float ridges=F.noise(t*.16);
float v=F.noise(t*.53+Pos.z*.03);
float3 tree=Texture2DSample(Bark,BarkSampler,float2(Pos.x+.78*Pos.y,-Pos.z)/180.).rgb;
return tree*(.49+.58*ridges+.42*v);
""",.94,textures=('Bark',))
    make('M_NockBrook',"""
float ripple=F.noise(p*float2(.18,.012));
float shift=F.noise(p*.008);
float waves=F.noise(float2(p.x*.19+shift*9.,p.y*.033));
return lerp(float3(.012,.027,.024),float3(.075,.11,.098),shift*.56+waves*.28+ripple*.16)+.16*pow(waves,12.);
""",.39)
    make('M_NockNeedle','return Paint.rgb*(.78+.44*F.noise(p*.03));',.91,True)
    make('M_NockOutfit','return Paint.rgb*(.78+.35*F.noise(p*1.7));',.72)

def meshes():
    tasks=[]
    for src in sources.glob('SM_Nock*.glb'):
        path=folder+'/'+src.stem+'/StaticMeshes/'+src.stem
        if lib.does_asset_exist(path): continue
        t=u.AssetImportTask()
        t.filename=str(src)
        t.destination_path=folder
        t.automated=True
        tasks.append(t)
    if tasks: assets.import_asset_tasks(tasks)
    for t in tasks:
        for mesh in t.get_objects():
            if not isinstance(mesh,u.StaticMesh):continue
            name=mesh.get_name()
            print('Imported',mesh.get_path_name(),mesh.get_bounds())
            leaf=name in ('SM_NockFern','SM_NockFir','SM_NockSedge','SM_NockLitter')
            mesh.set_material(0,u.load_asset(folder+('/M_NockNeedle' if leaf else '/M_NockOutfit')))
            finish(mesh)

if not lib.does_asset_exist(folder+'/M_NockLoam'):
    textures()
    surfaces()
meshes()
