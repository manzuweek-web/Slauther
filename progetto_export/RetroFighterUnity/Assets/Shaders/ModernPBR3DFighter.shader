Shader "SlaughterOut3D/ModernPBR3DFighter"
{
    Properties
    {
        [Header(Modern PBR Maps)]
        _BaseMap ("Albedo Map (2K/4K)", 2D) = "white" {}
        _BaseColor ("Base Tint", Color) = (1, 1, 1, 1)
        _BumpMap ("Normal Map", 2D) = "bump" {}
        _BumpScale ("Normal Strength", Range(0, 2)) = 1.0
        _MetallicGlossMap ("Metallic (R) Smoothness (A)", 2D) = "white" {}
        _Metallic ("Metallic", Range(0, 1)) = 0.08
        _Smoothness ("Smoothness", Range(0, 1)) = 0.45
        _OcclusionMap ("Ambient Occlusion", 2D) = "white" {}
        _OcclusionStrength ("AO Strength", Range(0, 1)) = 0.85

        [Header(Skin Subsurface Scattering)]
        _SubsurfaceStrength ("Skin SSS Wrap", Range(0, 1)) = 0.25
        _SubsurfaceColor ("Subsurface Tint", Color) = (0.85, 0.34, 0.24, 1.0)

        [Header(Tekken 8 x Naruto Storm Dynamic Combat Lighting)]
        _RimColor ("Cinematic Fresnel Rim Color", Color) = (0.88, 0.94, 1.0, 1.0)
        _RimPower ("Rim Tightness", Range(1, 8)) = 3.2
        _RimStrength ("Rim Intensity", Range(0, 1.5)) = 0.48
        _AuraColor ("Energy / Chakra / Coma Aura Color", Color) = (0.22, 0.78, 1.0, 1.0)
        _AuraIntensity ("Energy Aura Intensity", Range(0, 2.5)) = 0.0
        _HitFlash ("Impact / Armor Flash", Range(0, 1)) = 0.0
        _HitFlashColor ("Flash Color", Color) = (1, 1, 1, 1)

        [Header(World Wetness and Dynamic Impact Light)]
        _Wetness ("Wet Floor / Rain Specular Boost", Range(0, 1)) = 0.0
        _CombatLightPos ("Dynamic Combat VFX Light Pos", Vector) = (0, 1.5, 0, 0)
        _CombatLightColor ("Dynamic Combat VFX Light Color", Color) = (0.22, 0.78, 1.0, 1.0)
        _CombatLightIntensity ("Dynamic Combat Light Intensity", Range(0, 4)) = 0.0
    }

    SubShader
    {
        Tags { "RenderType"="Opaque" "RenderPipeline"="UniversalPipeline" "Queue"="Geometry" }
        LOD 300

        Pass
        {
            Name "ModernPBRForward"
            Tags { "LightMode"="UniversalForward" }
            Cull Back

            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma target 3.5
            #pragma multi_compile _ _MAIN_LIGHT_SHADOWS _MAIN_LIGHT_SHADOWS_CASCADE
            #pragma multi_compile _ _ADDITIONAL_LIGHTS_VERTEX _ADDITIONAL_LIGHTS
            #pragma multi_compile_fragment _ _SHADOWS_SOFT
            #pragma multi_compile_fog

            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Lighting.hlsl"

            TEXTURE2D(_BaseMap);          SAMPLER(sampler_BaseMap);
            TEXTURE2D(_BumpMap);          SAMPLER(sampler_BumpMap);
            TEXTURE2D(_MetallicGlossMap); SAMPLER(sampler_MetallicGlossMap);
            TEXTURE2D(_OcclusionMap);     SAMPLER(sampler_OcclusionMap);

            CBUFFER_START(UnityPerMaterial)
                float4 _BaseMap_ST;
                float4 _BaseColor;
                float  _BumpScale;
                float  _Metallic;
                float  _Smoothness;
                float  _OcclusionStrength;
                float  _SubsurfaceStrength;
                float4 _SubsurfaceColor;
                float4 _RimColor;
                float  _RimPower;
                float  _RimStrength;
                float4 _AuraColor;
                float  _AuraIntensity;
                float  _HitFlash;
                float4 _HitFlashColor;
                float  _Wetness;
                float4 _CombatLightPos;
                float4 _CombatLightColor;
                float  _CombatLightIntensity;
            CBUFFER_END

            struct Attributes
            {
                float4 positionOS : POSITION;
                float3 normalOS   : NORMAL;
                float4 tangentOS  : TANGENT;
                float2 uv         : TEXCOORD0;
                float4 color      : COLOR;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv         : TEXCOORD0;
                float3 posWS      : TEXCOORD1;
                float3 normalWS   : TEXCOORD2;
                float4 tangentWS  : TEXCOORD3;
                float  fogFactor  : TEXCOORD4;
                float3 vertexTint : TEXCOORD5;
            };

            Varyings vert(Attributes IN)
            {
                Varyings OUT;
                VertexPositionInputs posInputs = GetVertexPositionInputs(IN.positionOS.xyz);
                VertexNormalInputs normInputs = GetVertexNormalInputs(IN.normalOS, IN.tangentOS);

                OUT.positionCS = posInputs.positionCS;
                OUT.posWS = posInputs.positionWS;
                OUT.normalWS = normInputs.normalWS;
                OUT.tangentWS = float4(normInputs.tangentWS, IN.tangentOS.w);
                OUT.uv = TRANSFORM_TEX(IN.uv, _BaseMap);
                OUT.fogFactor = ComputeFogFactor(posInputs.positionCS.z);
                OUT.vertexTint = lerp(float3(1.0, 1.0, 1.0), IN.color.rgb, 0.5);
                return OUT;
            }

            half4 frag(Varyings IN) : SV_Target
            {
                half4 albedoSample = SAMPLE_TEXTURE2D(_BaseMap, sampler_BaseMap, IN.uv) * _BaseColor;
                half4 metalSmooth = SAMPLE_TEXTURE2D(_MetallicGlossMap, sampler_MetallicGlossMap, IN.uv);
                half aoSample = SAMPLE_TEXTURE2D(_OcclusionMap, sampler_OcclusionMap, IN.uv).g;
                half3 normalTS = UnpackNormalScale(SAMPLE_TEXTURE2D(_BumpMap, sampler_BumpMap, IN.uv), _BumpScale);

                float3 bitangentWS = cross(IN.normalWS, IN.tangentWS.xyz) * IN.tangentWS.w;
                float3x3 tbn = float3x3(IN.tangentWS.xyz, bitangentWS, IN.normalWS);
                float3 normalWS = normalize(mul(normalTS, tbn));
                float3 viewDirWS = normalize(GetWorldSpaceViewDir(IN.posWS));

                SurfaceData surfaceData = (SurfaceData)0;
                surfaceData.albedo = albedoSample.rgb * IN.vertexTint * lerp(1.0, 0.82, _Wetness);
                surfaceData.metallic = saturate(_Metallic * metalSmooth.r);
                surfaceData.smoothness = saturate(lerp(_Smoothness * metalSmooth.a, 0.92, _Wetness));
                surfaceData.occlusion = lerp(1.0, aoSample, _OcclusionStrength);
                surfaceData.alpha = 1.0;

                InputData inputData = (InputData)0;
                inputData.positionWS = IN.posWS;
                inputData.normalWS = normalWS;
                inputData.viewDirectionWS = viewDirWS;
                inputData.shadowCoord = TransformWorldToShadowCoord(IN.posWS);
                inputData.fogCoord = IN.fogFactor;
                inputData.bakedGI = SampleSH(normalWS);

                // Full Unity URP Cook-Torrance GGX Physically Based Lighting + IBL + Cascaded Soft Shadows
                half4 pbrColor = UniversalFragmentPBR(inputData, surfaceData);
                float3 col = pbrColor.rgb;

                // Subtle Subsurface Scattering wrap for realistic human skin
                if (_SubsurfaceStrength > 0.001)
                {
                    Light mainLight = GetMainLight(inputData.shadowCoord);
                    float wrap = saturate((dot(normalWS, mainLight.direction) + 0.45) / 1.45);
                    float backScatter = pow(saturate(dot(viewDirWS, -mainLight.direction)), 2.5);
                    col += surfaceData.albedo * _SubsurfaceColor.rgb * mainLight.color * ((wrap * 0.35 + backScatter * 0.4) * _SubsurfaceStrength);
                }

                // Dynamic Real-Time 3D Combat VFX Point Light (Electric / Overdrive / Laser / Occult Sparks)
                if (_CombatLightIntensity > 0.001)
                {
                    float3 toVfx = _CombatLightPos.xyz - IN.posWS;
                    float dist = length(toVfx);
                    float3 lDir = toVfx / max(dist, 0.001);
                    float atten = 1.0 / (1.0 + dist * dist * 0.35);
                    float ndl = saturate(dot(normalWS, lDir));
                    float3 H = normalize(lDir + viewDirWS);
                    float spec = pow(saturate(dot(normalWS, H)), lerp(12.0, 96.0, surfaceData.smoothness));
                    col += _CombatLightColor.rgb * (_CombatLightIntensity * atten) * (surfaceData.albedo * ndl + spec * 0.45);
                }

                // Cinematic Rim Highlight + Energy / Chakra / Coma Awakening Fresnel Aura
                float fresnel = pow(1.0 - saturate(dot(normalWS, viewDirWS)), _RimPower);
                col += _RimColor.rgb * (fresnel * _RimStrength);
                if (_AuraIntensity > 0.001)
                {
                    float auraF = pow(1.0 - saturate(dot(normalWS, viewDirWS)), 1.8);
                    col += _AuraColor.rgb * (auraF * _AuraIntensity);
                }

                col = lerp(col, _HitFlashColor.rgb, _HitFlash);
                col = MixFog(col, IN.fogFactor);
                return half4(col, 1.0);
            }
            ENDHLSL
        }

        UsePass "Universal Render Pipeline/Lit/ShadowCaster"
        UsePass "Universal Render Pipeline/Lit/DepthOnly"
    }
}
