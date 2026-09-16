//------------------------------------------------------------------------------------------------
float3 DecodeRGBToXYZ(float3 color)
{
    return (color * 2.0) - 1.0;
}

//------------------------------------------------------------------------------------------------
struct Light
{
    float4 c_color;
    float3 c_worldPosition;
    float  EMPTY_PADDING;
    float3 c_spotForward;
    float  c_ambience; 
    float  c_innerRadius;
    float  c_outerRadius; 
    float  c_innerDotThreshold; 
    float  c_outerDotThreshold; 
};


//------------------------------------------------------------------------------------------------
struct VertexInput
{
    float3 a_position    : VERTEX_POSITION;
    float4 a_color       : VERTEX_COLOR;
    float2 a_uvTexCoords : VERTEX_UVTEXCOORDS;
    float3 a_tangent     : VERTEX_TANGENT;
    float3 a_bitangent   : VERTEX_BITANGENT;
    float3 a_normal      : VERTEX_NORMAL;
	
	uint   a_vertexID	 : SV_VertexID;
};

//------------------------------------------------------------------------------------------------
struct VertexOutPixelIn 
{
	float4 v_position		: SV_Position;
	float4 v_color			: SURFACE_COLOR;
	float2 v_uvTexCoords	: SURFACE_UVTEXCOORDS;
    float3 v_worldPos       : WORLD_POSITION;
    float3 v_worldTangent   : WORLD_TANGENT;
    float3 v_worldBitangent : WORLD_BITANGENT;
    float3 v_worldNormal    : WORLD_NORMAL;
};

//------------------------------------------------------------------------------------------------
cbuffer CameraConstants : register(b2)
{
	float4x4	c_renderToClip;	
	float4x4	c_cameraToRender;
	float4x4	c_worldToCamera;
    float3      c_cameraWorldPos;
    float       EMPTY_PADDING0;
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register( b3 )
{
	float4x4	c_modelToWorld;		
	float4		c_modelTint;	
};

//------------------------------------------------------------------------------------------------
#define MAX_LIGHTS 8
cbuffer LightConstants : register( b4 )
{
    float4 c_sunColor;
    float3 c_sunNormal;
    int    c_numLights;
    Light  c_lightsArray[ MAX_LIGHTS ];
};

//------------------------------------------------------------------------------------------------
cbuffer MaterialConstants : register( b9 )
{
    float  c_metallic;
    float  c_roughness;
    float  c_ambientOcclusion;
    float  EMPTY_PADDING2;
    float4 c_emissiveColor;
    float  c_emissiveIntensity;
    float3 EMPTY_PADDING3;
};

//------------------------------------------------------------------------------------------------
Texture2D<float4>	t_diffuseTexture   : register( t0 );
SamplerState		s_diffuseSampler   : register( s0 );

Texture2D<float4>   t_normalTexture    : register( t1 );
SamplerState        s_normalSampler    : register( s1 );

Texture2D<float4>   t_roughnessTexture : register( t3 );
SamplerState        s_roughnessSampler : register( s3 );

Texture2D<float4>   t_aoTexture        : register( t4 );
SamplerState        s_aoSampler        : register( s4 );

Texture2D<float4>   t_metallicTexture  : register( t5 );
SamplerState        s_metallicSampler  : register( s5 );
 


//------------------------------------------------------------------------------------------------
VertexOutPixelIn VertexMain( VertexInput input )
{
	VertexOutPixelIn output;
	
	float4 modelPos = float4( input.a_position, 1.0 );	
	float4 worldPos		= mul( c_modelToWorld, modelPos );		
	float4 cameraPos	= mul( c_worldToCamera, worldPos );		
	float4 renderPos	= mul( c_cameraToRender, cameraPos );	
	float4 clipPos		= mul( c_renderToClip, renderPos );	
	
    float4 modelTangent     = float4( input.a_tangent, 0.0 );
    float4 modelBitangent   = float4( input.a_bitangent, 0.0 );
    float4 modelNormal      = float4( input.a_normal, 0.0 );
                            
    float4 worldTangent     = mul( c_modelToWorld, modelTangent );
    float4 worldBitangent   = mul( c_modelToWorld, modelBitangent );
    float4 worldNormal      = mul( c_modelToWorld, modelNormal );
	
	output.v_position		= clipPos;
	output.v_color			= input.a_color;
    output.v_uvTexCoords    = input.a_uvTexCoords;
    
    output.v_worldPos       = worldPos.xyz;
    output.v_worldTangent   = worldTangent.xyz;
    output.v_worldBitangent = worldBitangent.xyz;
    output.v_worldNormal    = worldNormal.xyz;
	
	return output;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( VertexOutPixelIn input ) : SV_Target0
{
	float2 uvCoords                     = input.v_uvTexCoords;
	float4 diffuseTexel                 = t_diffuseTexture.Sample( s_diffuseSampler, uvCoords );
    diffuseTexel.rgb                    = pow( diffuseTexel.rgb, float3( 2.2f, 2.2f, 2.2f ) );
    
    float4 roughnessTexel               = t_roughnessTexture.Sample( s_roughnessSampler, uvCoords );
    float4 normalTexel                  = t_normalTexture.Sample( s_normalSampler, uvCoords );
    
	float4 surfaceColor                 = input.v_color;  // vertex color
	float4 modelColor                   = c_modelTint;
    
    float ambientOcclusion              = saturate( t_aoTexture.Sample( s_aoSampler, uvCoords ).r * c_ambientOcclusion );
	                    
    float3 pixelNormalTBNSpace          = normalize(DecodeRGBToXYZ(normalTexel.rgb));
    
    float3   surfaceTangentWorldSpace   = normalize( input.v_worldTangent );
    float3   surfaceBitangentWorldSpace = normalize( input.v_worldBitangent );
    float3   surfaceNormalWorldSpace    = normalize( input.v_worldNormal );
    float3x3 tbnToWorld                 = float3x3( surfaceTangentWorldSpace, surfaceBitangentWorldSpace, surfaceNormalWorldSpace );
    float3   pixelNormalWorldSpace      = normalize(mul(pixelNormalTBNSpace, tbnToWorld));
    
    float3 pixelToCameraDir             = normalize( c_cameraWorldPos - input.v_worldPos );
    float3 surfaceToLightDirection      = normalize( -c_sunNormal);
    float3 halfwayDirection             = normalize( pixelToCameraDir + surfaceToLightDirection );
                                        
    float normalDotLight                = saturate(dot(pixelNormalWorldSpace, surfaceToLightDirection));
    float normalDotCamera               = saturate(dot(pixelNormalWorldSpace, pixelToCameraDir));
    float normalDotHalfway              = saturate(dot(pixelNormalWorldSpace, halfwayDirection));
    float halfwayDotCamera              = saturate( dot( halfwayDirection,        pixelToCameraDir        ) );
                                        
    float roughness                     = clamp( roughnessTexel.r * c_roughness, 0.04f, 1.0f );
    float roughnessSquared              = roughness * roughness;
    float roughnessFourthPower          = roughnessSquared * roughnessSquared;
    float normalDotHalfwaySquared       = normalDotHalfway * normalDotHalfway;
    float distributionDenominatorBase   = normalDotHalfwaySquared * ( roughnessFourthPower - 1.0f ) + 1.0f;
    float distributionDenominator       = 3.14159265359f * distributionDenominatorBase * distributionDenominatorBase;
    float normalDistribution            = roughnessFourthPower / max( distributionDenominator, 0.000001f );
                                        
	float4 diffuseColor                 = diffuseTexel * surfaceColor * modelColor;
    if (diffuseColor.a <= 0.001f)
    {
        discard;
    }
    
    float3 baseColor                    = diffuseColor.rgb;
    float metallic                      = saturate( t_metallicTexture.Sample( s_metallicSampler, uvCoords ).r * c_metallic );
    
    float3 dielectricBaseReflectivity   = float3( 0.04f, 0.04f, 0.04f );
    float3 baseReflectivity             = lerp( dielectricBaseReflectivity, baseColor, metallic );
    float  oneMinusHalfwayDotCamera     = 1.0f - halfwayDotCamera;
    float  fresnelPower                 = pow(oneMinusHalfwayDotCamera, 5.0f);
    float3 fresnelReflectance           = baseReflectivity + ( 1.0f - baseReflectivity ) * fresnelPower;
    
    float geometryRoughness             = roughness + 1.0f;
    float geometryFactor                = geometryRoughness * geometryRoughness / 8.0f;
    float geometryFromCameraDenominator = normalDotCamera * (1.0f - geometryFactor) + geometryFactor;
    float geometryFromCamera            = normalDotCamera / max( geometryFromCameraDenominator, 0.000001f );
    float geometryFromLightDenominator  = normalDotLight * (1.0f - geometryFactor) + geometryFactor;
    float geometryFromLight             = normalDotLight / max(geometryFromLightDenominator, 0.000001f);
    float geometryOcclusion             = geometryFromCamera * geometryFromLight;
    
    
    float3 specularNumerator            = normalDistribution * fresnelReflectance * geometryOcclusion;
    float  specularDenominator          = 4.0f * normalDotCamera * normalDotLight;
    float3 specularReflection           = specularNumerator / max( specularDenominator, 0.000001f );
	

    float3 specularEnergyContribution = fresnelReflectance;
    float3 diffuseEnergyContribution  = float3(1.0f, 1.0f, 1.0f) - specularEnergyContribution;
    diffuseEnergyContribution *= 1.0f - metallic;
    
    float3 diffuseReflection = diffuseEnergyContribution * baseColor / 3.14159265359f;
    float3 incomingLightRadiance = c_sunColor.rgb * c_sunColor.w;
    
    float3 directLighting = ( diffuseReflection + specularReflection ) * incomingLightRadiance * normalDotLight;
    
    float3 temporaryAmbientLighting = baseColor * ( 1.0f - metallic ) * 0.2f * ambientOcclusion;
    float3 emissiveLighting         = c_emissiveColor.rgb * c_emissiveIntensity;
    float3 finalColorRGB            = directLighting + temporaryAmbientLighting + emissiveLighting;
    
    return float4(finalColorRGB, diffuseColor.a);
}