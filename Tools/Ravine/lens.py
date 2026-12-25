import unreal as u
ed = u.MaterialEditingLibrary
m = u.load_asset('/Game/Core/M_NockLens')
c = ed.get_material_property_input_node(m, u.MaterialProperty.MP_EMISSIVE_COLOR)
assert isinstance(c, u.MaterialExpressionCustom)
c.modify()
c.set_editor_property('code', """
float2 uv = GetViewportUV(Parameters);
float2 p = uv * 2.0 - 1.0;
float r2 = dot(p, p);
float2 bend = p * r2 * Optics;

// Authentic wide-angle bodycam barrel curve: tight center for aim, natural bow near frame edges.
float dist_k = 0.016 + 0.042 * smoothstep(0.20, 1.55, r2);
float2 center = uv - bend * dist_k;

// Subtle edge-weighted radial chromatic aberration (no VR rainbow smear).
float2 split = bend * (0.00025 + 0.00085 * r2);

float2 px = View.ViewSizeAndInvSize.zw;
float3 col = SceneTextureLookup(ViewportUVToSceneTextureUV(center, 14), 14, true).rgb;
col.r = SceneTextureLookup(ViewportUVToSceneTextureUV(center + split, 14), 14, true).r;
col.b = SceneTextureLookup(ViewportUVToSceneTextureUV(center - split, 14), 14, true).b;

// Subtle bodycam digital micro-sharpening in the center, slight lens softness at extreme corners.
float3 sL = SceneTextureLookup(ViewportUVToSceneTextureUV(center + float2(-px.x, 0), 14), 14, true).rgb;
float3 sR = SceneTextureLookup(ViewportUVToSceneTextureUV(center + float2( px.x, 0), 14), 14, true).rgb;
float3 sU = SceneTextureLookup(ViewportUVToSceneTextureUV(center + float2(0, -px.y), 14), 14, true).rgb;
float3 sD = SceneTextureLookup(ViewportUVToSceneTextureUV(center + float2(0,  px.y), 14), 14, true).rgb;
float3 blur = (sL + sR + sU + sD) * 0.25;
float edge_soft = smoothstep(0.65, 1.75, r2);
float sharp_amt = lerp(0.28, -0.14, edge_soft);
col = max(col + (col - blur) * sharp_amt, 0.0);

// Slight cool overcast documentary cast.
float lum = dot(col, float3(0.2126, 0.7152, 0.0722));
col = lerp(col, lum.xxx, 0.14);
col *= float3(0.98, 1.00, 1.02);

// Authentic CMOS sensor shadow lift + lens-hood corner vignette.
float vig = 1.0 - 0.30 * smoothstep(0.45, 1.88, r2);
col *= vig;
col += float3(0.014, 0.017, 0.020) * saturate(1.0 - lum * 2.3);

// High-ISO bodycam grain, strongest in deep forest shadows.
float noise = frac(52.982 * frac(dot(Parameters.SvPosition.xy, float2(0.06711056, 0.00583715)) + View.GameTime * 0.79)) - 0.5;
col += noise * Grain * 0.026 * saturate(1.15 - lum * 1.40);

return lerp(col, float3(0.124, 0.013, 0.011), Wound * smoothstep(0.24, 1.36, r2));
""")
ed.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m, False)
print('LENS POLISHED')
