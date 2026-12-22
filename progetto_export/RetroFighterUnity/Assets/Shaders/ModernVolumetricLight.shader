Shader "SlaughterOut3D/ModernVolumetricLight"
{
    Properties
    {
        _LightColor ("Volumetric Shaft Color", Color) = (1.0, 0.78, 0.45, 0.22)
        _Softness ("Edge Fresnel Softness", Range(0.5, 4.0)) = 2.0
        _HeightFade ("Vertical Attenuation", Range(0.2, 4.0)) = 1.4
        _ShimmerSpeed ("Atmospheric Dust Shimmer", Range(0, 3)) = 0.65
    }

    SubShader
    {
        Tags { "Queue"="Transparent" "RenderType"="Transparent" "RenderPipeline"="UniversalPipeline" }
        Blend SrcAlpha One
        ZWrite Off
        Cull Off

        Pass
        {
            Name "ModernVolumetricShaft"
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma target 3.0
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            CBUFFER_START(UnityPerMaterial)
                float4 _LightColor;
                float  _Softness;
                float  _HeightFade;
                float  _ShimmerSpeed;
            CBUFFER_END

            struct Attributes
            {
                float4 positionOS : POSITION;
                float3 normalOS   : NORMAL;
                float2 uv         : TEXCOORD0;
            };

            struct Varyings
            {
                float4 positionCS : SV_POSITION;
                float2 uv         : TEXCOORD0;
                float3 posWS      : TEXCOORD1;
                float3 normalWS   : TEXCOORD2;
            };

            Varyings vert(Attributes IN)
            {
                Varyings OUT;
                VertexPositionInputs posInputs = GetVertexPositionInputs(IN.positionOS.xyz);
                OUT.positionCS = posInputs.positionCS;
                OUT.posWS = posInputs.positionWS;
                OUT.normalWS = normalize(TransformObjectToWorldNormal(IN.normalOS));
                OUT.uv = IN.uv;
                return OUT;
            }

            half4 frag(Varyings IN) : SV_Target
            {
                float3 viewDir = normalize(GetWorldSpaceViewDir(IN.posWS));
                float edgeFade = pow(abs(dot(normalize(IN.normalWS), viewDir)), _Softness);
                float vertFade = pow(saturate(IN.uv.y), _HeightFade) * saturate((1.0 - IN.uv.y) * 5.0);
                float shimmer = 0.88 + 0.12 * sin(IN.posWS.y * 2.5 - _Time.y * _ShimmerSpeed + IN.posWS.x * 1.4);
                float alpha = _LightColor.a * edgeFade * vertFade * shimmer;
                return half4(_LightColor.rgb, saturate(alpha));
            }
            ENDHLSL
        }
    }
}
