/*[Vertex]*/
#if defined(USE_LIGHT) && !defined(USE_FAST_LIGHT)
#define PER_PIXEL_LIGHTING
#endif
in vec2 attr_TexCoord0;
#if defined(USE_LIGHTMAP) || defined(USE_TCGEN)
in vec2 attr_TexCoord1;
in vec2 attr_TexCoord2;
in vec2 attr_TexCoord3;
in vec2 attr_TexCoord4;
#endif
in vec4 attr_Color;

in vec3 attr_Position;
in vec3 attr_Normal;
#if defined(PER_PIXEL_LIGHTING)
in vec4 attr_Tangent;
#endif

#if defined(USE_VERTEX_ANIMATION)
in vec3 attr_Position2;
in vec3 attr_Normal2;
in vec4 attr_Tangent2;
#elif defined(USE_SKELETAL_ANIMATION)
in uvec4 attr_BoneIndexes;
in vec4 attr_BoneWeights;
#endif

#if defined(USE_LIGHT) && !defined(USE_LIGHT_VECTOR)
in vec3 attr_LightDirection;
#endif

layout(std140) uniform Camera
{
	mat4 u_viewProjectionMatrix;
	vec4 u_ViewInfo;
	vec3 u_ViewOrigin;
	vec3 u_ViewForward;
	vec3 u_ViewLeft;
	vec3 u_ViewUp;
#ifdef REND2_RENDMD
	mat4 u_AAAPrevViewProjection;	// r_aaa, see aaaConst_t in tr_local.h
	vec4 u_AAA0;	// on, reflections, contact shadows, map lights
	vec4 u_AAA1;	// sabers, noise frame, steps, distance
	vec4 u_AAA2;	// depth scale, depth bias, history mips, reflection strength
	vec4 u_AAA3;	// film lighting of the rooms, seconds, bodies, strength of their shadows
	vec4 u_AAA4;	// zones, columns, light strips above this y, baked light
	vec4 u_AAAZoneMin[4];
	vec4 u_AAAZoneMax[4];
	vec4 u_AAAZoneLamp[4];
	vec4 u_AAAColumn[16];
	vec4 u_AAABody[6];
	vec4 u_AAASphere[48];
	vec4 u_AAABladeA[8];
	vec4 u_AAABladeB[8];
	vec4 u_Out[6];		// open worlds: on, shadow maps reach, tan of the sun's height; sun; sky; light from the sand; map corner, 1 / size, size; town
#endif /* REND2_RENDMD */
};

layout(std140) uniform Entity
{
	mat4 u_ModelMatrix;
	vec4 u_LocalLightOrigin;
	vec3 u_AmbientLight;
	float u_entityTime;
	vec3 u_DirectedLight;
	float u_FXVolumetricBase;
	vec3 u_ModelLightDir;
	float u_VertexLerp;
	vec4 u_SlicePlanes[4]; // saber slice: world space cut planes (tr_saberslice.h)
	vec4 u_SliceSign;
	int u_SliceCount;
	float u_SliceHeat;
	vec4 u_AmbientCube[6]; // r_ambientCube: +x -x +y -y +z -z, [0].w = 1 when valid
};

#if defined(USE_SKELETAL_ANIMATION)
layout(std140) uniform Bones
{
	mat3x4 u_BoneMatrices[MAX_G2_BONES];
	uvec4 u_BoneSlice[MAX_G2_BONES / 16]; // saber slice: 2 bits per cut per bone
};
#endif

#if defined(USE_DELUXEMAP)
uniform vec4   u_EnableTextures; // x = normal, y = deluxe, z = specular, w = cube
#endif

#if defined(USE_TCGEN) || defined(USE_LIGHTMAP)
uniform int u_TCGen0;
uniform vec3 u_TCGen0Vector0;
uniform vec3 u_TCGen0Vector1;
uniform int u_TCGen1;
#endif

#if defined(USE_TCMOD)
uniform vec4 u_DiffuseTexMatrix;
uniform vec4 u_DiffuseTexOffTurb;
#endif

uniform vec4 u_BaseColor;
uniform vec4 u_VertColor;
uniform vec4 u_Disintegration;
uniform int u_ColorGen;

#if defined(PER_PIXEL_LIGHTING) && defined(USE_NORMALMAP) && defined(USE_PARALLAXMAP)
uniform sampler2D u_NormalMap;
#endif

out vec4 var_TexCoords;
out vec4 var_Color;
#if defined(USE_SKELETAL_ANIMATION)
// saber slice (SJE): world position and the per-cut values (> 0 = cut away, +-1000 = not a plane cut here)
// for the flat cap and the glowing seam in the fragment stage
out vec3 var_SlicePos;
out vec4 var_SliceD;
#endif

#if defined(PER_PIXEL_LIGHTING)
out vec4 var_Normal;
out vec4 var_Tangent;
out vec4 var_ViewDir;
out vec4 var_LightDir;
#else
out vec3 var_Position;
out vec3 var_Normal;
#endif

vec4 CalcColor(vec3 position)
{
	vec4 color = vec4(1.0);
	if (u_ColorGen == CGEN_DISINTEGRATION_1)
	{
		vec3 delta = u_Disintegration.xyz - position;
		float sqrDistance = dot(delta, delta);
		if (sqrDistance < u_Disintegration.w)
		{
			color = vec4(0.0);
		}
		else if (sqrDistance < u_Disintegration.w + 60.0)
		{
			color = vec4(0.0, 0.0, 0.0, 1.0);
		}
		else if (sqrDistance < u_Disintegration.w + 150.0)
		{
			color = vec4(0.435295, 0.435295, 0.435295, 1.0);
		}
		else if (sqrDistance < u_Disintegration.w + 180.0)
		{
			color = vec4(0.6862745, 0.6862745, 0.6862745, 1.0);
		}
		return color;
	}
	else if (u_ColorGen == CGEN_DISINTEGRATION_2)
	{
		vec3 delta = u_Disintegration.xyz - position;
		float sqrDistance = dot(delta, delta);
		if (sqrDistance < u_Disintegration.w)
		{
			return vec4(0.0);
		}
		return color;
	}
	return color;
}

#if defined(USE_TCGEN) || defined(USE_LIGHTMAP)
vec2 GenTexCoords(int TCGen, vec3 position, vec3 normal, vec3 TCGenVector0, vec3 TCGenVector1)
{
	vec2 tex = attr_TexCoord0;

	switch (TCGen)
	{
		case TCGEN_LIGHTMAP:
			tex = attr_TexCoord1;
		break;

		case TCGEN_LIGHTMAP1:
			tex = attr_TexCoord2;
		break;

		case TCGEN_LIGHTMAP2:
			tex = attr_TexCoord3;
		break;

		case TCGEN_LIGHTMAP3:
			tex = attr_TexCoord4;
		break;

		case TCGEN_ENVIRONMENT_MAPPED:
		{
			vec3 localOrigin = (inverse(u_ModelMatrix) * vec4(u_ViewOrigin, 1.0)).xyz;
			vec3 viewer = normalize(localOrigin - position);
			vec2 ref = reflect(viewer, normal).yz;
			tex.s = ref.x * -0.5 + 0.5;
			tex.t = ref.y *  0.5 + 0.5;
		}
		break;

		case TCGEN_ENVIRONMENT_MAPPED_SP:
		{
			vec3 localOrigin = (inverse(u_ModelMatrix) * vec4(u_ViewOrigin, 1.0)).xyz;
			vec3 viewer = normalize(localOrigin - position);
			vec2 ref = reflect(viewer, normal).xy;
			tex.s = ref.x * -0.5;
			tex.t = ref.y * -0.5;
		}
		break;

		case TCGEN_ENVIRONMENT_MAPPED_SP_FP:
		{
			vec2 ref = reflect(u_ModelLightDir.xyz, normal).xy;
			tex.s = ref.x * -0.5 + 0.5 * u_ModelLightDir.x;
			tex.t = ref.y * -0.5 + 0.5 * u_ModelLightDir.y;
		}
		break;

		case TCGEN_VECTOR:
		{
			tex = vec2(dot(position, TCGenVector0), dot(position, TCGenVector1));
		}
		break;
	}

	return tex;
}
#endif

#if defined(USE_TCMOD)
vec2 ModTexCoords(vec2 st, vec3 position, vec4 texMatrix, vec4 offTurb)
{
	float amplitude = offTurb.z;
	float phase = offTurb.w * 2.0 * M_PI;
	vec2 st2;
	st2.x = st.x * texMatrix.x + (st.y * texMatrix.z + offTurb.x);
	st2.y = st.x * texMatrix.y + (st.y * texMatrix.w + offTurb.y);

	vec2 offsetPos = vec2(position.x + position.z, position.y);

	vec2 texOffset = sin(offsetPos * (2.0 * M_PI / 1024.0) + vec2(phase));

	return st2 + texOffset * amplitude;
}
#endif

#if defined(USE_SKELETAL_ANIMATION)
mat4x3 GetBoneMatrix(uint index)
{
	mat3x4 bone = u_BoneMatrices[index];
	return mat4x3(
		bone[0].x, bone[1].x, bone[2].x,
		bone[0].y, bone[1].y, bone[2].y,
		bone[0].z, bone[1].z, bone[2].z,
		bone[0].w, bone[1].w, bone[2].w);
}
#endif

#if defined(USE_SKELETAL_ANIMATION)
// saber slice (tr_saberslice.h): one clip distance per cut, the positive side of a cut is cut away
float SliceValue(int cut, uint mode, vec3 wsPos)
{
	float d = -1000.0;
	if (mode == 1u)
		d = dot(u_SlicePlanes[cut].xyz, wsPos) - u_SlicePlanes[cut].w;
	else if (mode == 2u)
		d = 1000.0;
	return d * u_SliceSign[cut];
}

void SliceClip(vec3 wsPos)
{
	gl_ClipDistance[0] = 1.0;
	gl_ClipDistance[1] = 1.0;
	gl_ClipDistance[2] = 1.0;
	gl_ClipDistance[3] = 1.0;
	var_SlicePos = wsPos;
	var_SliceD = vec4(-1000.0);
	if (u_SliceCount <= 0)
		return;

	// the bone this vertex mostly follows
	uint bone = attr_BoneIndexes[0];
	float w = attr_BoneWeights[0];
	if (attr_BoneWeights[1] > w) { bone = attr_BoneIndexes[1]; w = attr_BoneWeights[1]; }
	if (attr_BoneWeights[2] > w) { bone = attr_BoneIndexes[2]; w = attr_BoneWeights[2]; }
	if (attr_BoneWeights[3] > w) { bone = attr_BoneIndexes[3]; }
	uint bits = (u_BoneSlice[bone >> 4u][(bone >> 2u) & 3u] >> ((bone & 3u) * 8u)) & 255u;

	var_SliceD.x = SliceValue(0, bits & 3u, wsPos);
	gl_ClipDistance[0] = -var_SliceD.x;
	if (u_SliceCount > 1)
	{
		var_SliceD.y = SliceValue(1, (bits >> 2u) & 3u, wsPos);
		gl_ClipDistance[1] = -var_SliceD.y;
	}
	if (u_SliceCount > 2)
	{
		var_SliceD.z = SliceValue(2, (bits >> 4u) & 3u, wsPos);
		gl_ClipDistance[2] = -var_SliceD.z;
	}
	if (u_SliceCount > 3)
	{
		var_SliceD.w = SliceValue(3, (bits >> 6u) & 3u, wsPos);
		gl_ClipDistance[3] = -var_SliceD.w;
	}
}
#endif

void main()
{
#if defined(USE_VERTEX_ANIMATION)
	vec3 position  = mix(attr_Position,    attr_Position2,    u_VertexLerp);
	vec3 normal    = mix(attr_Normal,      attr_Normal2,      u_VertexLerp);
	#if defined(PER_PIXEL_LIGHTING)
	vec3 tangent   = mix(attr_Tangent.xyz, attr_Tangent2.xyz, u_VertexLerp);
	#endif
#elif defined(USE_SKELETAL_ANIMATION)
	mat4x3 influence =
		GetBoneMatrix(attr_BoneIndexes[0]) * attr_BoneWeights[0] +
        GetBoneMatrix(attr_BoneIndexes[1]) * attr_BoneWeights[1] +
        GetBoneMatrix(attr_BoneIndexes[2]) * attr_BoneWeights[2] +
        GetBoneMatrix(attr_BoneIndexes[3]) * attr_BoneWeights[3];

    vec3 position = influence * vec4(attr_Position, 1.0);
    vec3 normal = normalize(influence * vec4(attr_Normal - vec3(0.5), 0.0));
	#if defined(PER_PIXEL_LIGHTING)
		vec3 tangent = normalize(influence * vec4(attr_Tangent.xyz - vec3(0.5), 0.0));
	#endif
#else
	vec3 position  = attr_Position;
	vec3 normal    = attr_Normal;
  #if defined(PER_PIXEL_LIGHTING)
	vec3 tangent   = attr_Tangent.xyz;
  #endif
#endif

#if !defined(USE_SKELETAL_ANIMATION)
	normal  = normal  * 2.0 - vec3(1.0);
  #if defined(PER_PIXEL_LIGHTING)
	tangent = tangent * 2.0 - vec3(1.0);
  #endif
#endif

	vec4 wsPosition = u_ModelMatrix * vec4(position, 1.0);
#if defined(USE_SKELETAL_ANIMATION)
	SliceClip(wsPosition.xyz);
#endif

#if defined(USE_TCGEN)
	vec2 texCoords = GenTexCoords(u_TCGen0, position.xyz, normal, u_TCGen0Vector0, u_TCGen0Vector1);
#else
	vec2 texCoords = attr_TexCoord0.st;
#endif

#if defined(USE_TCMOD)
	var_TexCoords.xy = ModTexCoords(texCoords, position, u_DiffuseTexMatrix, u_DiffuseTexOffTurb);
#else
	var_TexCoords.xy = texCoords;
#endif

	vec4 disintegration = CalcColor(position);

	gl_Position = u_viewProjectionMatrix * wsPosition;

	position  = wsPosition.xyz;
	normal    = normalize(mat3(u_ModelMatrix) * normal);
  #if defined(PER_PIXEL_LIGHTING)
	tangent   = normalize(mat3(u_ModelMatrix) * tangent);
  #endif

#if defined(USE_LIGHT_VECTOR)
	vec3 L = u_LocalLightOrigin.xyz;
#elif defined(PER_PIXEL_LIGHTING)
	vec3 L = attr_LightDirection * 2.0 - vec3(1.0);
	L = (u_ModelMatrix * vec4(L, 0.0)).xyz;
#endif

#if defined(USE_LIGHTMAP)
	var_TexCoords.zw = GenTexCoords(u_TCGen1, vec3(0.0), vec3(0.0), vec3(0.0), vec3(0.0));
#endif

	if ( u_FXVolumetricBase > 0.0 )
	{
		vec3 viewForward = u_ViewForward.xyz;

		float d = clamp(dot(normalize(viewForward), normal), 0.0, 1.0);
		d = d * d;
		d = d * d;

		var_Color = vec4(u_FXVolumetricBase * (1.0 - d));
	}
	else
	{
		var_Color = u_VertColor * attr_Color + u_BaseColor;

		#if defined(USE_LIGHT_VECTOR) && defined(USE_FAST_LIGHT)
			float sqrLightDist = dot(L, L);
			float NL = clamp(dot(normal, L) / sqrt(sqrLightDist), 0.0, 1.0);
			var_Color.rgb *= u_DirectedLight * NL + u_AmbientLight;
		#endif
	}
	var_Color *= disintegration;

#if defined(PER_PIXEL_LIGHTING)
  var_LightDir = vec4(L, 0.0);
  #if defined(USE_DELUXEMAP)
	var_LightDir -= u_EnableTextures.y * var_LightDir;
  #endif
#endif

#if defined(PER_PIXEL_LIGHTING)
	vec3 viewDir = u_ViewOrigin.xyz - position;
	var_Tangent = vec4(tangent,   (attr_Tangent.w * 2.0 - 1.0));

	#if defined(USE_NORMALMAP) && defined(USE_PARALLAXMAP)
	  vec3 bitangent = cross(normal, tangent) * var_Tangent.w;
	  mat3 TBN = mat3(tangent, bitangent, normal);
	  vec3 tangentViewDir = viewDir * TBN;

	  // normal map aspect correction for parallax mapping
	  vec2 normalSize = vec2(textureSize(u_NormalMap, 0));
	  float normalMapAspect = normalSize.y / normalSize.x;

	  tangentViewDir *= vec3(
	  	max(1.0, normalMapAspect),
	  	max(1.0, 1.0 / normalMapAspect),
	  	1.0
	  );
	#else
	  vec3 tangentViewDir = vec3(0.0);
	#endif

	// store tangent view direction in other outs to save space
	var_LightDir.w = tangentViewDir.x;
	var_Normal  = vec4(normal,    tangentViewDir.y);
	var_ViewDir = vec4(viewDir,   tangentViewDir.z);
#else
	var_Normal = normal;
	var_Position = position;
#endif
}

/*[Fragment]*/
#if defined(USE_LIGHT) && !defined(USE_FAST_LIGHT)
#define PER_PIXEL_LIGHTING
#endif

layout(std140) uniform Scene
{
	vec4 u_PrimaryLightOrigin;
	vec3 u_PrimaryLightAmbient;
	int  u_globalFogIndex;
	vec3 u_PrimaryLightColor;
	float u_PrimaryLightRadius;
	float u_frameTime;
	float u_deltaTime;
};

layout(std140) uniform Camera
{
	mat4 u_viewProjectionMatrix;
	vec4 u_ViewInfo;
	vec3 u_ViewOrigin;
	vec3 u_ViewForward;
	vec3 u_ViewLeft;
	vec3 u_ViewUp;
#ifdef REND2_RENDMD
	mat4 u_AAAPrevViewProjection;	// r_aaa, see aaaConst_t in tr_local.h
	vec4 u_AAA0;	// on, reflections, contact shadows, map lights
	vec4 u_AAA1;	// sabers, noise frame, steps, distance
	vec4 u_AAA2;	// depth scale, depth bias, history mips, reflection strength
	vec4 u_AAA3;	// film lighting of the rooms, seconds, bodies, strength of their shadows
	vec4 u_AAA4;	// zones, columns, light strips above this y, baked light
	vec4 u_AAAZoneMin[4];
	vec4 u_AAAZoneMax[4];
	vec4 u_AAAZoneLamp[4];
	vec4 u_AAAColumn[16];
	vec4 u_AAABody[6];
	vec4 u_AAASphere[48];
	vec4 u_AAABladeA[8];
	vec4 u_AAABladeB[8];
	vec4 u_Out[6];
#endif /* REND2_RENDMD */
};

layout(std140) uniform Entity
{
	mat4 u_ModelMatrix;
	vec4 u_LocalLightOrigin;
	vec3 u_AmbientLight;
	float u_entityTime;
	vec3 u_DirectedLight;
	float u_FXVolumetricBase;
	vec3 u_ModelLightDir;
	float u_VertexLerp;
	vec4 u_SlicePlanes[4]; // saber slice: world space cut planes (tr_saberslice.h)
	vec4 u_SliceSign;
	int u_SliceCount;
	float u_SliceHeat;
	vec4 u_AmbientCube[6]; // r_ambientCube: +x -x +y -y +z -z, [0].w = 1 when valid
};

struct Light
{
	vec4 origin;
	vec3 color;
	float radius;
};

layout(std140) uniform Lights
{
	uniform mat4 u_ShadowMvp;
	uniform mat4 u_ShadowMvp2;
	uniform mat4 u_ShadowMvp3;
	int u_NumLights;
#ifdef REND2_RENDMD
	float u_Rend2Exposure;	// what rend2 would show this scene with, see GameLight
	float u_Rend2White;
#endif /* REND2_RENDMD */
	Light u_Lights[32];
};

uniform int u_LightMask;
uniform sampler2D u_DiffuseMap;
#ifdef REND2_RENDMD
uniform sampler2D u_AAAHistoryMap;
uniform sampler2D u_AAADepthMap;
#endif /* REND2_RENDMD */

#if defined(USE_LIGHTMAP)
uniform sampler2D u_LightMap;
#endif

#if defined(PER_PIXEL_LIGHTING)
#if defined(USE_NORMALMAP)
uniform sampler2D u_NormalMap;
#endif

#if defined(USE_DELUXEMAP)
uniform sampler2D u_DeluxeMap;
#endif

#if defined(USE_SPECULARMAP)
uniform sampler2D u_SpecularMap;
#endif

#if defined(USE_SHADOWMAP)
uniform sampler2DArrayShadow u_ShadowMap;
#endif

#if defined(USE_SSAO)
uniform sampler2D u_SSAOMap;
#endif

#if defined(USE_DSHADOWS)
uniform sampler2DArrayShadow u_ShadowMap2;
#endif

#if defined(USE_CUBEMAP)
uniform samplerCube u_CubeMap;
uniform sampler2D u_EnvBrdfMap;
#endif
#endif

// x = glow out, y = deluxe, z = screen shadow, w = cube
uniform vec4 u_EnableTextures;

uniform vec4 u_NormalScale;
uniform vec4 u_SpecularScale;
uniform float u_ParallaxBias;
uniform vec4 u_SkinParams;

#if defined(PER_PIXEL_LIGHTING) && defined(USE_CUBEMAP)
uniform vec4 u_CubeMapInfo;
#endif

#if defined(USE_ALPHA_TEST)
uniform int u_AlphaTestType;
#endif

in vec4 var_TexCoords;
in vec4 var_Color;
#if defined(USE_SKELETAL_ANIMATION)
in vec3 var_SlicePos;	// saber slice (SJE): see the vertex stage
in vec4 var_SliceD;
#endif

#if defined(PER_PIXEL_LIGHTING)
in vec4 var_Normal;
in vec4 var_Tangent;
in vec4 var_ViewDir;
in vec4 var_LightDir;
#else
in vec3 var_Position;
in vec3 var_Normal;
#endif

out vec4 out_Color;
out vec4 out_Glow;
out vec4 out_SsrMask;	// r_ssr material mask (Jace 2026-11-04)
uniform float u_SsrNoReflect;

#if defined(USE_SHADOWMAP)
// depth is GL_DEPTH_COMPONENT16
// so the maximum error is 1.0 / 2^16
#define DEPTH_MAX_ERROR 0.0000152587890625

// Input: It uses texture coords as the random number seed.
// Output: Random number: [0,1), that is between 0.0 and 0.999999... inclusive.
// Author: Michael Pohoreski
// Copyright: Copyleft 2012 :-)
// Source: http://stackoverflow.com/questions/5149544/can-i-generate-a-random-number-inside-a-pixel-shader

float random( const vec2 p )
{
  // We need irrationals for pseudo randomness.
  // Most (all?) known transcendental numbers will (generally) work.
  const vec2 r = vec2(
    23.1406926327792690,  // e^pi (Gelfond's constant)
     2.6651441426902251); // 2^sqrt(2) (Gelfond-Schneider constant)
  //return fract( cos( mod( 123456789., 1e-7 + 256. * dot(p,r) ) ) );
  return mod( 123456789., 1e-7 + 256. * dot(p,r) );
}

const vec2 poissonDisk[16] = vec2[16](
	vec2( -0.94201624, -0.39906216 ),
	vec2( 0.94558609, -0.76890725 ),
	vec2( -0.094184101, -0.92938870 ),
	vec2( 0.34495938, 0.29387760 ),
	vec2( -0.91588581, 0.45771432 ),
	vec2( -0.81544232, -0.87912464 ),
	vec2( -0.38277543, 0.27676845 ),
	vec2( 0.97484398, 0.75648379 ),
	vec2( 0.44323325, -0.97511554 ),
	vec2( 0.53742981, -0.47373420 ),
	vec2( -0.26496911, -0.41893023 ),
	vec2( 0.79197514, 0.19090188 ),
	vec2( -0.24188840, 0.99706507 ),
	vec2( -0.81409955, 0.91437590 ),
	vec2( 0.19984126, 0.78641367 ),
	vec2( 0.14383161, -0.14100790 )
);

float PCF(const sampler2DArrayShadow shadowmap, const float layer, const vec2 st, const float dist, float PCFScale)
{
	float mult;
	float scale = PCFScale / r_shadowMapSize;

#if defined(USE_SHADOW_FILTER)
	float r = random(gl_FragCoord.xy / r_FBufScale);
	float sinr = sin(r);
	float cosr = cos(r);
	mat2 rmat = mat2(cosr, sinr, -sinr, cosr) * scale;

	mult =  texture(shadowmap, vec4(st + rmat * vec2(-0.7055767, 0.196515), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(0.3524343, -0.7791386), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(0.2391056, 0.9189604), layer, dist));
  #if defined(USE_SHADOW_FILTER2)
	mult += texture(shadowmap, vec4(st + rmat * vec2(-0.07580382, -0.09224417), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(0.5784913, -0.002528916), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(0.192888, 0.4064181), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(-0.6335801, -0.5247476), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(-0.5579782, 0.7491854), layer, dist));
	mult += texture(shadowmap, vec4(st + rmat * vec2(0.7320465, 0.6317794), layer, dist));

	mult *= 0.11111;
  #else
    mult *= 0.33333;
  #endif
#else
	float r = random(gl_FragCoord.xy / r_FBufScale);
	float sinr = sin(r);
	float cosr = cos(r);
	mat2 rmat = mat2(cosr, sinr, -sinr, cosr) * scale;

	mult =  texture(shadowmap, vec4(st, layer, dist));
	for (int i = 0; i < 16; i++)
	{
		vec2 delta = rmat * poissonDisk[i];
		mult += texture(shadowmap, vec4(st + delta, layer, dist));
	}
	mult *= 1.0 / 17.0;
#endif

	return mult;
}

float sunShadow(in vec3 viewOrigin, in vec3 viewDir, in vec3 biasOffset, in sampler2DArrayShadow shadowMapCascades)
{
	vec4 biasPos = vec4(viewOrigin - viewDir + biasOffset, 1.0);
	float cameraDistance = length(viewDir);

	const float PCFScale = 1.5;
	const float edgeBias = 0.5 - ( 4.0 * PCFScale / r_shadowMapSize );
	float edgefactor = 0.0;
	const float fadeTo = 1.0;
	float result = 1.0;

	vec4 shadowpos = u_ShadowMvp * biasPos;
	shadowpos.xyz = shadowpos.xyz / shadowpos.w * 0.5 + 0.5;
	if (all(lessThanEqual(abs(shadowpos.xyz - vec3(0.5)), vec3(edgeBias))))
	{
		vec3 dCoords = smoothstep(0.3, 0.45, abs(shadowpos.xyz - vec3(0.5)));
		edgefactor = 2.0 * PCFScale * clamp(dCoords.x + dCoords.y + dCoords.z, 0.0, 1.0);
		result = PCF(shadowMapCascades,
					 0.0,
					 shadowpos.xy,
					 shadowpos.z,
					 PCFScale + edgefactor);
	}
	else
	{
		shadowpos = u_ShadowMvp2 * (biasPos + vec4(biasOffset, 0.0));
		shadowpos.xyz = shadowpos.xyz / shadowpos.w * 0.5 + 0.5;
		if (all(lessThanEqual(abs(shadowpos.xyz - vec3(0.5)), vec3(edgeBias))))
		{
			vec3 dCoords = smoothstep(0.3, 0.45, abs(shadowpos.xyz - vec3(0.5)));
			edgefactor = 0.5 * PCFScale * clamp(dCoords.x + dCoords.y + dCoords.z, 0.0, 1.0);
			result = PCF(shadowMapCascades,
						 1.0,
						 shadowpos.xy,
						 shadowpos.z,
						 PCFScale + edgefactor);
		}
		else
		{
			shadowpos = u_ShadowMvp3 * (biasPos + vec4(biasOffset, 0.0));
			shadowpos.xyz = shadowpos.xyz / shadowpos.w * 0.5 + 0.5;
			if (all(lessThanEqual(abs(shadowpos.xyz - vec3(0.5)), vec3(1.0))))
			{
				result = PCF(shadowMapCascades,
							 2.0,
							 shadowpos.xy,
							 shadowpos.z,
							 PCFScale);
				float fade = clamp(cameraDistance / r_shadowCascadeZFar * 10.0 - 9.0, 0.0, 1.0);
				result = mix(result, fadeTo, fade);
			}
		}
	}

	return result;
}
#endif

#ifdef REND2_RENDMD
#if defined(USE_SHADOWMAP)
// open worlds: the cascades are wide, so the way off the surface grows with the size of their dots
float OutShadow(vec3 P, vec3 Ng, vec3 L, float dist, in sampler2DArrayShadow maps)
{
	float nl = clamp(dot(Ng, L), 0.0, 1.0), sum = 0.0, left = 1.0;
	for (int c = 0; c < 3 && left > 0.0; c++)
	{
		mat4 m = c == 0 ? u_ShadowMvp : c == 1 ? u_ShadowMvp2 : u_ShadowMvp3;
		float dot1 = 2.0 / (max(length(vec3(m[0][0], m[1][0], m[2][0])), 1e-9) * r_shadowMapSize);
		vec4 q = m * vec4(P + Ng * dot1 * (1.3 + 2.4 * (1.0 - nl)) + L * dot1 * 0.8, 1.0); q.xyz = q.xyz / q.w * 0.5 + 0.5;
		vec2 e = abs(q.xy - 0.5); float in1 = 1.0 - smoothstep(0.42, 0.485, max(e.x, e.y)); if (abs(q.z - 0.5) > 0.5) in1 = 0.0;
		if (in1 <= 0.0) continue;
		sum += left * in1 * PCF(maps, float(c), q.xy, q.z, c == 0 ? 2.0 : 1.25); left *= 1.0 - in1;
	}
	return sum + left;
}
#endif

#endif /* REND2_RENDMD */
#if defined(USE_PARALLAXMAP)
float RayIntersectDisplaceMap(in vec2 inDp, in vec2 ds, in sampler2D normalMap, in float parallaxBias)
{
	const int linearSearchSteps = 16;
	const int binarySearchSteps = 8;

	vec2 dp = fract(inDp - parallaxBias * ds);

	// current size of search window
	float size = 1.0 / float(linearSearchSteps);

	// current depth position
	float depth = 0.0;

	// best match found (starts with last position 1.0)
	float bestDepth = 1.0;

	vec2 dx = dFdx(inDp);
	vec2 dy = dFdy(inDp);

	// try sampling at least one border pixel
	vec2 tMin = (vec2(0.0) - dp) / ds;
	vec2 tMax = (vec2(1.0) - dp) / ds;
	vec2 t = max(tMin, tMax);
	float tExit  = min(t.x, t.y);
	float stepFraction = fract(tExit / size) * size;
	depth -= size-stepFraction;

	// search front to back for first point inside object
	for(int i = 0; i < linearSearchSteps; ++i)
	{
		depth += size;

		// height is flipped before uploaded to the gpu
		float t = textureGrad(normalMap, dp + ds * depth, dx, dy).r;

		if(depth >= t)
		{
			bestDepth = depth;	// store best depth
			break;
		}
	}

	depth = bestDepth;

	// recurse around first point (depth) for closest match
	for(int i = 0; i < binarySearchSteps; ++i)
	{
		size *= 0.5;

		// height is flipped before uploaded to the gpu
		float t = textureGrad(normalMap, dp + ds * depth, dx, dy).r;

		if(depth >= t)
		{
			bestDepth = depth;
			depth -= 2.0 * size;
		}

		depth += size;
	}

	float beforeDepth = textureGrad(normalMap,  dp + ds * (depth-size), dx, dy).r - depth + size;
	float afterDepth  = textureGrad(normalMap, dp + ds * depth, dx, dy).r - depth;
	float deltaDepth = beforeDepth - afterDepth;
	float weight = mix(0.0, beforeDepth / deltaDepth , deltaDepth > 0);
	bestDepth += weight*size;

	return bestDepth - parallaxBias;
}
#endif

vec2 GetParallaxOffset(in vec2 texCoords, in vec3 tangentDir)
{
#if defined(USE_PARALLAXMAP)
	vec3 offsetDir = normalize(tangentDir);
	offsetDir.xy *= -u_NormalScale.a / offsetDir.z;

	return offsetDir.xy * RayIntersectDisplaceMap(texCoords, offsetDir.xy, u_NormalMap, u_ParallaxBias);
#else
	return vec2(0.0);
#endif
}

float D_Charlie(in float a, in float NH)
{
	// Estevez and Kulla 2017, "Production Friendly Microfacet Sheen BRDF"
	float invAlpha = 1.0 / a;
	float cos2h = NH * NH;
	float sin2h = max(1.0 - cos2h, 0.0078125); // 2^(-14/2), so sin2h^2 > 0 in fp16
	return (2.0 + invAlpha) * pow(sin2h, invAlpha * 0.5) / (2.0 * M_PI);
}

float V_Neubelt(in float NV, in float NL)
{
	// Neubelt and Pettineo 2013, "Crafting a Next-gen Material Pipeline for The Order: 1886"
	return 1.0 / (4.0 * (NL + NV - NL * NV));
}

float D_Ashikhmin(float roughness, float nh){
                float a2 = roughness * roughness;
                float cos2h = nh * nh ;
                float sin2h = max(1.0 - cos2h, 0.0078125); // 2^(-14/2), so sin2h^2 > 0 in fp16
	            float sin4h = sin2h * sin2h;
                float cot2 = -cos2h / (a2 * sin2h);
	            return 1.0 / (M_PI * (4.0 * a2 + 1.0) * sin4h) * (4.0 * exp(cot2) + sin4h);

            }

vec3 Specular_CharlieSheen(float Roughness, float NoH, float NoV, float NoL, vec3 SpecularColor, float cloth)
{
	float D = cloth > 0.f ? D_Ashikhmin(Roughness, NoH) : D_Charlie(Roughness, NoH);

	return (D * V_Neubelt(NoV, NoL)) * SpecularColor; //No fresnel in the documentation.
}

vec3 Fresnel_Schlick(const vec3 f0, float f90, float VoH)
{
	// Schlick 1994, "An Inexpensive BRDF Model for Physically-Based Rendering"
	return f0 + (f90 - f0) * pow(1.0 - VoH, 5.f);
}

vec3 Diff_Burley(float roughness, float NoV, float NoL, float LoH)
{
	// Burley 2012, "Physically-Based Shading at Disney"
	float f90 = 0.5 + 2.0 * roughness * LoH * LoH;
	vec3 lightScatter = Fresnel_Schlick(vec3(1.0), f90, NoL);
	vec3 viewScatter = Fresnel_Schlick(vec3(1.0), f90, NoV);
	return lightScatter * viewScatter * (1.0 / M_PI);
}

vec3 F_Schlick(in vec3 SpecularColor, in float VH)
{
	float Fc = pow(1 - VH, 5);
	return clamp(50.0 * SpecularColor.g, 0.0, 1.0) * Fc + (1 - Fc) * SpecularColor; //hacky way to decide if reflectivity is too low (< 2%)
}

float D_GGX( in float NH, in float a )
{
	/*float alphaSq = roughness*roughness;
	float f = (NH * alphaSq - NH) * NH + 1.0;
	return alphaSq / (f * f);*/

	float a2 = a * a;
	float d = (NH * a2 - NH) * NH + 1;
	return a2 / (M_PI * d * d);
}

// Appoximation of joint Smith term for GGX
// [Heitz 2014, "Understanding the Masking-Shadowing Function in Microfacet-Based BRDFs"]
float V_SmithJointApprox(in float a, in float NV, in float NL)
{
	float Vis_SmithV = NL * (NV * (1 - a) + a);
	float Vis_SmithL = NV * (NL * (1 - a) + a);
	return 0.5 * (1.0 / (Vis_SmithV + Vis_SmithL));
}

float CalcVisibility(in float NL, in float NE, in float roughness)
{
	float alphaSq = roughness * roughness;

	float lambdaE = NL * sqrt((-NE * alphaSq + NE) * NE + alphaSq);
	float lambdaL = NE * sqrt((-NL * alphaSq + NL) * NL + alphaSq);

	return 0.5 / (lambdaE + lambdaL);
}

// http://www.frostbite.com/2014/11/moving-frostbite-to-pbr/
vec3 CalcSpecular(
	in vec3 specular,
	in float NH,
	in float NL,
	in float NE,
	in float LH,
	in float VH,
	in float roughness
)
{
	//Using #if to define our BRDF's is a good idea.
#if !defined(USE_CLOTH_BRDF) //should define this as the base BRDF
	vec3  F = F_Schlick(specular, VH);
	float D = D_GGX(NH, roughness);
	float V = V_SmithJointApprox(roughness, NE, NL);
#else //and define this as the cloth BRDF
	//this cloth model essentially uses the metallic input to help transition from isotropic to anisotropic reflections.
	//as cloth is a microfibre structure, cloth like velevet and silk tends to have anisotropy.
	vec3 F = specular; //this shading model omits fresnel
	float D = D_Charlie(roughness, NH);
	float V = V_Neubelt(NE, NL);
#endif

	return D * F * V;
}

//Energy conserving wrap term.
float WrapLambert(in float NL, in float w)
{
	return clamp((NL + w) / pow(1.0 + w, 2.0), 0.0, 1.0);
}

vec3 Diffuse_Lambert(in vec3 DiffuseColor)
{
	return DiffuseColor * (1.0 / M_PI);
}

vec3 CalcDiffuse(
	in vec3 diffuse,
	in float NE,
	in float NL,
	in float LH,
	in float roughness
)
{
	//Using #if to define our diffuse's is a good idea.
#if !defined(USE_CLOTH_BRDF) //should define this as the base BRDF
	return Diffuse_Lambert(diffuse);
#else //and define this as the cloth diffuse
	//this cloth model has a wrapped diffuse, we can be energy conservant here.
	vec3 d = Diffuse_Lambert(diffuse);
	d *= WrapLambert(NL, 0.5);
	// Cheap subsurface scatter
	// ideally we should actually have a new colour for subsurface, but for cloth most times it makes sense to just use the diffuse.
	d *= clamp(diffuse + NL, 0.0, 1.0);
	return d;
#endif
}

#ifdef REND2_RENDMD
// Solid sabers off: the lights of the game (sabers, shots) look as in rend2. There they are added to the finished colour of a
// surface, not in linear light, where the same light would be far too strong in a dark room and lost in a bright one.
bool FlatSabers() { return u_AAA0.x > 0.5 && u_AAA1.x < 0.0; }
vec3 Painted(vec3 c) { return pow(max(c, vec3(0.0)), vec3(0.4545455)); }
// rend2's tone curve (tonemap.glsl) and the way back
vec3 Rend2Curve(vec3 x) { return (0.22 * x * x + 0.03 * x + 0.002) / (0.22 * x * x + 0.30 * x + 0.06) - 0.01 / 0.30; }
vec3 Rend2Before(vec3 y)
{
	y += 0.01 / 0.30;
	vec3 a = 0.22 * (1.0 - y), b = 0.03 - 0.30 * y, c = 0.002 - 0.06 * y;
	return (-b + sqrt(max(b * b - 4.0 * a * c, vec3(0.0)))) / (2.0 * a);
}
// the film curve of this look (fsFinal in tr_aaa.cpp: contrast, ACES) and the way back
vec3 Film(vec3 x)
{
	x = 0.18 * pow(max(x, vec3(1e-6)) / 0.18, vec3(1.08));
	return Painted((x * (x + 0.0245786) - 0.000090537) / (x * (0.983729 * x + 0.4329510) + 0.238081));
}
vec3 FilmBefore(vec3 y)
{
	y = pow(y, vec3(2.2));
	vec3 a = 1.0 - 0.983729 * y, b = 0.0245786 - 0.4329510 * y, c = 0.000090537 + 0.238081 * y;
	return 0.18 * pow((-b + sqrt(b * b + 4.0 * a * c)) / (2.0 * a) / 0.18, vec3(1.0 / 1.08));
}
vec3 GameLight(vec3 scene, vec3 light)
{
	if (max(light.r, max(light.g, light.b)) <= 0.0)
		return scene;
	float scale = -u_AAA1.x;	// what a white picture is worth in the scene
	vec3 now = min(Film(scene / scale), vec3(0.96));
	vec3 lit = clamp(Rend2Curve(Rend2Before(now * u_Rend2White) + light * u_Rend2Exposure) / u_Rend2White, now, vec3(0.97));
	return scene + (FilmBefore(lit) - FilmBefore(now)) * scale;
}

#endif /* REND2_RENDMD */
float CalcLightAttenuation(float normDist)
{
	// zero light at 1.0, approximating q3 style
	float attenuation = 0.5 * normDist - 0.5;
	return clamp(attenuation, 0.0, 1.0);
}

#if defined(USE_DSHADOWS)
#define DEPTH_MAX_ERROR 0.0000152587890625

vec2 poissonDiscPolar[9] = vec2[9]
(
vec2(-0.7055767, 0.196515),    vec2(0.3524343, -0.7791386),
vec2(0.2391056, 0.9189604),    vec2(-0.07580382, -0.09224417),
vec2(0.5784913, -0.002528916), vec2(0.192888, 0.4064181),
vec2(-0.6335801, -0.5247476),  vec2(-0.5579782, 0.7491854),
vec2(0.7320465, 0.6317794)
);

// based on https://www.gamedev.net/forums/topic/687535-implementing-a-cube-map-lookup-function/5337472/
vec3 sampleCube(in vec3 v)
{
	vec3 vAbs = abs(v);
	float ma = 0.0;
	vec2 uv = vec2(0.0);
	float faceIndex = 0.0;
	if(vAbs.z >= vAbs.x && vAbs.z >= vAbs.y)
	{
		faceIndex = v.z < 0.0 ? 5.0 : 4.0;
		ma = 0.5 / vAbs.z;
		uv = vec2(v.z < 0.0 ? -v.x : v.x, -v.y);
	}
	else if(vAbs.y >= vAbs.x)
	{
		faceIndex = v.y < 0.0 ? 3.0 : 2.0;
		ma = 0.5 / vAbs.y;
		uv = vec2(v.x, v.y < 0.0 ? -v.z : v.z);
	}
	else
	{
		faceIndex = v.x < 0.0 ? 1.0 : 0.0;
		ma = 0.5 / vAbs.x;
		uv = vec2(v.x < 0.0 ? v.z : -v.z, -v.y);
	}
	return vec3(uv * ma + 0.5, faceIndex);
}

float pcfShadow(in sampler2DArrayShadow depthMap, in vec3 L, in float distance, in int lightId)
{
	const int samples = 9;
	const float diskRadius = M_PI / 512.0;

	vec2 polarL = vec2(atan(L.z, L.x), acos(L.y));
	float shadow = 0.0;

	for (int i = 0; i < samples; ++i)
	{
		vec2 samplePolar = poissonDiscPolar[i] * diskRadius + polarL;
		vec3 sampleVec = vec3(0.0);
		sampleVec.x = cos(samplePolar.x) * sin(samplePolar.y);
		sampleVec.z = sin(samplePolar.x) * sin(samplePolar.y);
		sampleVec.y = cos(samplePolar.y);

		vec3 lookup = sampleCube(sampleVec) + vec3(0.0, 0.0, lightId * 6.0);

		shadow += texture(depthMap, vec4(lookup, distance));
	}
	shadow /= float(samples);
	return shadow;
}

float getLightDepth(in vec3 Vec, in float f)
{
	vec3 AbsVec = abs(Vec);
	float Z = max(AbsVec.x, max(AbsVec.y, AbsVec.z));

	const float n = 1.0;

	float NormZComp = (f + n) / (f - n) - 2 * f*n / (Z* (f - n));

	return ((NormZComp + 1.0) * 0.5);
}
#endif

#ifdef REND2_RENDMD
// ---------------------------------------------------------------- the rooms (rendmd/<map>/scene.cfg)
// strength of the baked light here, blended over 64 units at the borders
float AAARoomDim(vec3 P)
{
	float sum = 0.0, all = 0.0;
	for (int i = 0; i < int(u_AAA4.x); i++)
	{
		vec3 d = max(max(u_AAAZoneMin[i].xyz - P, P - u_AAAZoneMax[i].xyz), 0.0);
		float w = clamp(1.0 - max(d.x, max(d.y, d.z)) / 64.0, 0.0, 1.0);
		sum += w * u_AAAZoneLamp[i].w; all += w;
	}
	return all > 0.0 ? sum / all : 1.0;
}
// colour of the lamps and light strips here
vec3 AAALampTint(vec3 P)
{
	for (int i = 0; i < int(u_AAA4.x); i++)
		if (all(greaterThanEqual(P, u_AAAZoneMin[i].xyz)) && all(lessThan(P, u_AAAZoneMax[i].xyz)))
			return mix(vec3(1.0), u_AAAZoneLamp[i].rgb, clamp(u_AAA3.x, 0.0, 1.0));
	return vec3(1.0);
}

#if defined(PER_PIXEL_LIGHTING)
// ---------------------------------------------------------------- r_aaa (tr_aaa.cpp)
float AAANoise(float seed)
{
	if (u_AAA1.y < 0.0) return 0.5;	// no temporal smoothing: nothing would average the noise
	vec2 p = gl_FragCoord.xy + 5.588238 * (u_AAA1.y + seed * 17.0);
	return fract(52.9829189 * fract(dot(p, vec2(0.06711056, 0.00583715))));
}

float AAAEyeDistance(float d)
{
	return u_AAA2.x / (d * 2.0 - 1.0 + u_AAA2.y);
}

// the depth of the pixel itself. The smoothed one lies between a figure's edge and the ground behind it, where nothing is
float AAAPixelDistance(vec2 u)
{
	return AAAEyeDistance(texelFetch(u_AAADepthMap, clamp(ivec2(u * vec2(textureSize(u_AAADepthMap, 0))), ivec2(0), textureSize(u_AAADepthMap, 0) - 1), 0).r);
}

// the nearest thing in the four pixels the smoothed depth is made of
float AAANearestDistance(vec2 u)
{
	ivec2 size = textureSize(u_AAADepthMap, 0) - 1, p = ivec2(floor(u * vec2(size + 1) - 0.5));
	float d = 1e6;
	for (int i = 0; i < 4; i++)
		d = min(d, AAAEyeDistance(texelFetch(u_AAADepthMap, clamp(p + ivec2(i & 1, i >> 1), ivec2(0), size), 0).r));
	return d;
}

// follow a ray through the depth of the view. result: rgb last frame's light there, a how much to trust it
vec4 AAAReflection(vec3 P, vec3 N, vec3 R, vec3 bumpR, float NE, float roughness)
{
	float dist = u_AAA1.w * (u_AAA1.y < 0.0 ? 0.8 : mix(1.0, 0.4, roughness));	// nothing smooths: all pixels look at the same places
	vec3 start = P + N * (0.6 + 0.0015 * length(P - u_ViewOrigin));
	vec4 a = u_viewProjectionMatrix * vec4(start, 1.0);
	vec4 b = u_viewProjectionMatrix * vec4(start + R * dist, 1.0);
	vec4 full = b - a;
	if (b.w < 6.0)	// towards the camera: stop in front of it
	{
		float t = (a.w - 6.0) / max(a.w - b.w, 1e-4);
		if (t <= 0.0) return vec4(0.0);
		b = mix(a, b, t);
	}
	vec3 s0 = vec3(a.xy / a.w * 0.5 + 0.5, 1.0 / a.w), s1 = vec3(b.xy / b.w * 0.5 + 0.5, 1.0 / b.w), sd = s1 - s0;
	// cut at the edge of the view
	vec2 lim = (mix(vec2(0.0), vec2(1.0), greaterThan(sd.xy, vec2(0.0))) - s0.xy) / (sd.xy + vec2(1e-7) * sign(sd.xy + 1e-9));
	if (u_AAA1.y < 0.0) lim = mix(lim, vec2(1.0), lessThan(abs(sd.xy), vec2(1e-5)));	// straight up or across the view: no edge in its way there
	float tEnd = clamp(min(lim.x, lim.y), 0.0, 1.0);
	vec2 size = vec2(textureSize(u_AAADepthMap, 0));
	if (length(sd.xy * tEnd * size) < 1.5) return vec4(0.0);

	int steps = int(u_AAA1.z);
	float nearest = min(1.0 / s0.z, 1.0 / s1.z);	// nothing nearer to the eye than the ray itself can be what it hits
	float jitter = AAANoise(0.0), tPrev = 0.0, tHit = -1.0, best = 5.0, ahead = 1e6, rayPrev = 1.0 / s0.z;
	bool front = true;
	for (int i = 0; i < steps; i++)
	{
		float f = (float(i) + jitter) / float(steps);
		float t = tEnd * f * mix(f, 1.0, 0.35);	// finer near the surface
		vec3 s = s0 + sd * t;
		float d = textureLod(u_AAADepthMap, s.xy, 0.0).r;
		if (d >= 0.3)
		{
			float ray = 1.0 / s.z, behind = d < 0.999999 ? ray - AAAEyeDistance(d) : -1e6, at = t, past0 = behind, near = 0.0;
			// it was behind something, and came out and into this one since the last look
			bool other = u_AAA1.y < 0.0 && !front && behind > 0.0 && ray - behind > rayPrev;
			float from = rayPrev; rayPrev = ray;
			if (behind > 0.0 && (front || other || (u_AAA1.y >= 0.0 && behind < 14.0 + 0.02 * ray)))
			{
				float over = 0.0;
				if (front || other)	// it went through something since the last look: where?
				{
					float lo = tPrev;
					for (int k = 0; k < 6; k++)
					{
						float m = 0.5 * (lo + at); vec3 c = s0 + sd * m;
						float past = 1.0 / c.z - AAAEyeDistance(textureLod(u_AAADepthMap, c.xy, 0.0).r);
						if (past > 0.0 && (front || 1.0 / c.z - past > from)) { at = m; behind = past; }
						else { lo = m; ahead = past > 0.0 ? 1e6 : -past; }
					}
					over = at;
					// at a step in depth both sides count, the one the ray came nearest to wins (the front side only until a real hit)
					// (without smoothing only at a real step: on a plain front it was chance which side is nearer, and every other row went on through it)
					if (ahead < behind) { near = u_AAA1.y < 0.0 && behind < 14.0 + 0.02 * ray ? 0.0 : 1.0; at = lo; behind = ahead; }
					ray = 1.0 / (s0.z + sd.z * at);
				}
				// a big gap: it went past behind something. on it goes, but the nearest such place is kept: a stepped ceiling
				// hides its own next step, and giving up there left pale patches with ragged edges
				float gap = near + behind / (14.0 + 0.02 * ray);
				// it only passed behind a figure in front: no reflection of that one around its own outline
				if (AAANearestDistance((s0 + sd * (front || other ? over : at)).xy) < nearest - 2.0) gap = 9.0;
				else if (near == 0.0 && AAAPixelDistance((s0 + sd * at).xy) > ray + 14.0 + 0.02 * ray) gap = 9.0;
				if (gap < best) { best = gap; tHit = at; }
				if (gap <= 1.0 && near == 0.0) break;
			}
			front = past0 <= 0.0; ahead = front ? -past0 : 1e6;
		}
		tPrev = t;
	}
	if (tHit < 0.0) return vec4(0.0);
	float sure = 1.0 - smoothstep(1.0, 5.0, best);
	vec3 h = s0 + sd * tHit;

	// the point that was hit, where it was last frame
	vec2 n = h.xy * 2.0 - 1.0, dn = full.xy - n * full.w, nu = n * a.w - a.xy;
	float along = abs(dn.x) > abs(dn.y) ? nu.x / dn.x : nu.y / (abs(dn.y) < 1e-6 ? 1e-6 : dn.y);
	vec3 X = start + R * dist * clamp(along, 0.0, 1.0);
	vec4 q = u_AAAPrevViewProjection * vec4(X, 1.0);
	vec2 u = q.xy / q.w * 0.5 + 0.5;
	if (q.w <= 0.0 || any(lessThan(u, vec2(0.0))) || any(greaterThan(u, vec2(1.0)))) u = h.xy;
	// rough surfaces see a wider cone
	float cone = roughness * roughness * (u_AAA1.y < 0.0 ? 1.1 : 0.75) * length((h.xy - s0.xy) * size);
	if (u_AAA1.y < 0.0)
	{
		// the ray left the flat surface, so that neighbours find the same thing. Its bumps bend and soften what is seen there
		vec4 k = u_AAAPrevViewProjection * vec4(X + (bumpR - R) * dist * clamp(along, 0.0, 1.0), 1.0);
		if (k.w > 0.0 && q.w > 0.0)
		{
			vec2 off = k.xy / k.w * 0.5 + 0.5 - q.xy / q.w * 0.5 - 0.5;
			float far = length(off * size), most = 0.06 * size.y;
			off *= min(1.0, most / max(far, 1e-3));
			u = clamp(u + off * 0.33, vec2(0.0), vec2(1.0));
			cone = max(cone, min(far, most));
		}
	}
	vec3 c = textureLod(u_AAAHistoryMap, u, clamp(log2(max(cone, 1.0)), 0.0, u_AAA2.z)).rgb;
	vec2 e = min(h.xy, 1.0 - h.xy);
	float trust = sure * smoothstep(0.0, 0.10, e.x) * smoothstep(0.0, 0.10, e.y);
	trust *= 1.0 - smoothstep(0.36, 0.56, roughness);
	trust *= 1.0 - smoothstep(0.45, 1.0, along);
	return vec4(c / (1.0 + max(dot(c, vec3(0.2126, 0.7152, 0.0722)) - 4.0, 0.0) * 0.12), trust * u_AAA2.w);
}

// short ray towards the light: the small shadows a shadow map or lightmap cannot hold
float AAAContactShadow(vec3 P, vec3 N, vec3 L, float NL)
{
	float eye = length(P - u_ViewOrigin);
	float fade = u_AAA0.z * (1.0 - smoothstep(700.0, 1100.0, eye)) * smoothstep(0.0, 0.15, NL);
	if (fade <= 0.0) return 1.0;
	float len = clamp(eye * 0.045, 7.0, 26.0);
	vec4 a = u_viewProjectionMatrix * vec4(P + N * (0.25 + eye * 0.0015), 1.0), d = u_viewProjectionMatrix * vec4(L * len, 0.0);
	float j = AAANoise(3.0), occ = 0.0;
	for (int i = 0; i < 10; i++)
	{
		float f = (float(i) + j) / 10.0;
		vec4 s = a + d * f;
		if (s.w < 4.0) break;
		vec2 u = s.xy / s.w * 0.5 + 0.5;
		if (any(lessThan(u, vec2(0.0))) || any(greaterThan(u, vec2(1.0)))) break;
		float z = textureLod(u_AAADepthMap, u, 0.0).r;
		if (z < 0.3) continue;
		float behind = s.w - AAAEyeDistance(z);
		if (behind > 0.15 + eye * 0.0012 && behind < 7.0 + eye * 0.006 && abs(s.w - AAAPixelDistance(u) - 3.5) < 3.5 + eye * 0.006) { occ = 1.0 - f * f * 0.7; break; }
	}
	return 1.0 - occ * fade;
}

// what the bodies nearby take away. x of the light from all around, y of the light along L
vec2 AAABodyShadow(vec3 P, vec3 N, vec3 L)
{
	float all = 1.0, key = 1.0;
	for (int b = 0; b < int(u_AAA3.z); b++)
	{
		vec3 c = u_AAABody[b].xyz - P;
		if (dot(c, c) > 220.0 * 220.0) continue;
		for (int i = b * 8; i < b * 8 + 8; i++)
		{
			vec3 d = u_AAASphere[i].xyz - P; float r = u_AAASphere[i].w, l2 = max(dot(d, d), r * r), l = sqrt(l2), n = dot(N, d) / l;
			all *= 1.0 - clamp(n * 0.7 + 0.3, 0.0, 1.0) * min(r * r / l2, 1.0) * step(0.0, n + 0.3);
			// a round thing between here and a light about 25 degrees wide
			float a = dot(d, L);
			if (a > 0.0)
			{
				float off = sqrt(max(dot(d, d) - a * a, 0.0)), wide = r + a * 0.22;
				key *= 1.0 - (1.0 - smoothstep(max(r - a * 0.22, 0.0) * 0.6, wide, off)) * min(r * r / (a * a * 0.05 + r * r * 0.5), 1.0) * 0.75;
			}
		}
	}
	return mix(vec2(1.0), vec2(all, key), u_AAA3.w);
}

float AAASpecularOcclusion(float NE, float ao, float roughness)
{
	return clamp(pow(NE + ao, exp2(-16.0 * roughness - 1.0)) - 1.0 + ao, 0.0, 1.0);
}
#endif

#endif /* REND2_RENDMD */
#if defined(PER_PIXEL_LIGHTING)
#ifdef REND2_RENDMD
// ---------------------------------------------------------------- skin, hair, eyes (u_SkinParams.w: -1 skin, -2 hair, -3 eye; > 0 is the map maker's own skin and stays as it was)
vec3 AAAOrganic(vec3 N, vec3 n, vec3 L, vec3 E, float NE, vec3 diffuse, vec3 specular, float alpha, out vec3 shine)
{
	float kind = u_SkinParams.w; vec3 H = normalize(L + E); float raw = dot(N, L);
	if (kind > -1.5)
	{	// light that went in comes out a little further on: red furthest, so bumps are soft in red and sharp in blue
		vec3 nl = vec3(dot(normalize(mix(N, n, 0.70)), L), dot(normalize(mix(N, n, 0.35)), L), dot(normalize(mix(N, n, 0.15)), L));
		vec3 w = vec3(0.42, 0.17, 0.10);
		vec3 d = clamp((nl + w) / (1.0 + w), 0.0, 1.0); d = d * d * (0.35 + 0.65 * d) / (0.35 + 0.65) + d * 0.0;
		d = mix(d, clamp((nl + w) / ((1.0 + w) * (1.0 + w)), 0.0, 1.0), 0.65);
		// ears, nostrils, fingers with the light behind them
		float through = pow(clamp(dot(E, -normalize(L + n * 0.45)), 0.0, 1.0), 4.0) * (1.0 - NE) * 0.55;
		float NL = clamp(raw, 0.0, 1.0), NH = clamp(dot(N, H), 0.0, 1.0), VH = clamp(dot(E, H), 0.0, 1.0), LH = clamp(dot(L, H), 0.0, 1.0);
		// a dull layer and a thin film of oil over it
		vec3 f0 = max(specular, vec3(0.028));
		shine = (CalcSpecular(f0, NH, max(NL, 0.001), NE, LH, VH, max(alpha, 0.16)) * 0.70 + CalcSpecular(f0, NH, max(NL, 0.001), NE, LH, VH, 0.085) * 0.22) * NL;
		// painted hair and beards share the picture with the face: no oil on them
		shine *= mix(0.25, 1.0, smoothstep(0.03, 0.12, diffuse.r) * smoothstep(1.05, 1.30, diffuse.r / max(diffuse.b, 0.004)));
		return diffuse * (d + through * vec3(1.0, 0.20, 0.10));
	}
	if (kind < -2.5)
	{	// the wet front of the eye has its own smooth normal
		float NL = clamp(raw, 0.0, 1.0), nl = clamp(dot(n, L), 0.0, 1.0);
		shine = min(CalcSpecular(vec3(0.045), clamp(dot(n, H), 0.0, 1.0), max(nl, 0.001), max(dot(n, E), 0.02), clamp(dot(L, H), 0.0, 1.0), clamp(dot(E, H), 0.0, 1.0), 0.012) * nl, vec3(5.0));
		return diffuse * mix(NL, clamp(raw * 0.6 + 0.4, 0.0, 1.0), 0.5);
	}
	// hair: strands run down the head, the shine lies across them in two bands (Kajiya-Kay, Scheuermann)
	vec3 T = vec3(0.0, 0.0, 1.0) - N * N.z; T = normalize(T + vec3(1e-3, 2e-3, 0.0));
	float shift = (dot(diffuse, vec3(0.2126, 0.7152, 0.0722)) - 0.18) * 0.9;
	float a = dot(normalize(T + N * (shift - 0.08)), H), b = dot(normalize(T + N * (shift + 0.14)), H);
	float lit = clamp(raw * 0.65 + 0.35, 0.0, 1.0);
	shine = (vec3(0.030) * pow(max(1.0 - a * a, 0.0), 70.0) * smoothstep(-1.0, 0.0, a) + diffuse * 0.32 * pow(max(1.0 - b * b, 0.0), 22.0) * smoothstep(-1.0, 0.0, b)) * lit * clamp(raw * 1.5 + 0.3, 0.0, 1.0);
	// light from behind glows through the thin outline
	shine += diffuse * pow(clamp(dot(E, -L), 0.0, 1.0), 6.0) * pow(1.0 - NE, 3.0) * 0.8;
	return diffuse * lit * lit;
}

#if defined(USE_DSHADOWS)
// the shadow map was taken from the middle of the blade; the light is a rod: smear the lookup along it
float AAABladeShadow(vec3 P, vec3 n, vec3 A, vec3 B, vec3 mid, float reach, int id)
{
	float eye = length(P - mid), sum = 0.0, j = AAANoise(float(id) + 21.0);
	vec3 V = P + n * (0.6 + eye * 0.012) - mid, ax = normalize(B - A), dir = V / max(length(V), 0.1);
	vec3 along = ax - dir * dot(ax, dir), side = cross(dir, along);
	float far = max(abs(V.x), max(abs(V.y), abs(V.z))) * 0.988 - 0.4, z = getLightDepth(vec3(max(far, 1.0), 0.0, 0.0), reach);
	for (int k = 0; k < 8; k++)
	{
		float a = (float(k) + j) / 8.0, s = (a - 0.5) * 0.24, w = (fract(a * 5.0 + j) - 0.5) * 0.05;
		vec3 q = dir + along * s + side * w;
		sum += texture(u_ShadowMap2, vec4(sampleCube(-q) + vec3(0.0, 0.0, float(id) * 6.0), z));
	}
	return sum / 8.0;
}
#endif
// a lit saber: a rod of light from A to B (Karis 2013)
vec3 AAABladeLight(int b, Light light, int id, float mapped, vec3 P, vec3 N, vec3 n, vec3 E, float NE, vec3 diffuse, vec3 specular, float roughness)
{
	vec3 A = u_AAABladeA[b].xyz, B = u_AAABladeB[b].xyz, a = A - P, c = B - P; float reach = u_AAABladeB[b].w;
	vec3 ab = B - A; float s = clamp(-dot(a, ab) / max(dot(ab, ab), 1e-3), 0.0, 1.0); vec3 near = a + ab * s;
	float d = length(near), q = d / reach, w = clamp(1.0 - q * q * q * q, 0.0, 1.0); w *= w;
	if (w <= 0.0) return vec3(0.0);
	float la = length(a), lc = length(c);
	float form = 1.0 / (0.5 * (la * lc + dot(a, c)) + 2200.0), nl = 0.5 * (dot(N, a) / la + dot(N, c) / lc);
	float soft = u_SkinParams.w > 0.0 ? 0.35 : 0.0;	// light wraps around skin
	nl = clamp((mix(nl, dot(N, near) / d, 0.4) + soft) / (1.0 + soft), 0.0, 1.0);
	bool organic = u_SkinParams.w < -0.5;
	if (nl <= 0.0 && !organic) return vec3(0.0);
	if (organic) nl = max(nl, 0.25);
	float I = u_AAABladeA[b].w * form * w;
	#if defined(USE_DSHADOWS)
	if (mapped > 0.5 && I * nl > 0.0015) I *= AAABladeShadow(P, n, A, B, light.origin.xyz, light.radius, id);
	#endif
	vec3 L = near / d;
	if (u_AAA0.z > 0.0 && I * nl > 0.02) I *= AAAContactShadow(P, n, L, nl);
	if (organic)
	{
		vec3 mid = normalize(mix(near, 0.5 * (a + c), 0.5)), shine, d3 = AAAOrganic(N, n, mid, E, NE, diffuse, specular, max(roughness, 0.05), shine);
		return (d3 + min(shine, vec3(3.0))) * I;
	}
	// the point of the rod the mirror direction passes closest: a streak in polished floors
	vec3 R = reflect(-E, N); float ra = dot(R, ab), k = clamp((dot(R, a) * ra - dot(a, ab)) / max(dot(ab, ab) - ra * ra, 1e-3), 0.0, 1.0);
	vec3 M = a + ab * k, cr = dot(M, R) * R - M; M += cr * clamp(1.2 / max(length(cr), 1e-3), 0.0, 1.0);
	float lm = length(M), al = clamp(roughness + 1.2 / (3.0 * lm), 0.0, 1.0), norm = roughness / max(al, 1e-4); vec3 S = M / lm;
	#if defined(USE_SPECULARMAP)
	vec3 H = normalize(S + E); float sl = clamp(dot(N, S), 0.0, 1.0);
	float sI = u_AAABladeA[b].w * w * 0.10 / (lm * lm + 60.0);
	vec3 spec = CalcSpecular(specular, clamp(dot(N, H), 0.0, 1.0), max(sl, 0.001), NE, clamp(dot(S, H), 0.0, 1.0), clamp(dot(E, H), 0.0, 1.0), roughness) * (sl * norm * sI * (I / max(u_AAABladeA[b].w * form * w, 1e-6)));
	#else
	vec3 spec = vec3(0.0);
	#endif
	return diffuse * (I * nl) + min(spec, vec3(4.0));
}

#endif /* REND2_RENDMD */
vec3 CalcDynamicLightContribution(
	in float roughness,
	in vec3 N,
	in vec3 E,
	in vec3 viewOrigin,
	in vec3 viewDir,
	in float NE,
	in vec3 diffuse,
	in vec3 specular,
	in vec3 vertexNormal)
{
	vec3 outColor = vec3(0.0);
	vec3 position = viewOrigin - viewDir;
#ifdef REND2_RENDMD
	bool flatSabers = FlatSabers();	// rend2's own formula, for GameLight
#endif /* REND2_RENDMD */

	for ( int i = 0; i < min(u_NumLights, MAX_DLIGHTS); i++ )
	{
		if ( ( u_LightMask & ( 1 << i ) ) == 0 ) {
			continue;
		}
		Light light = u_Lights[i];

		vec3  L  = light.origin.xyz - position;
		float sqrLightDist = dot(L, L);

#ifdef REND2_RENDMD
		if (light.origin.w > 1.5)
		{
			outColor += light.color * AAABladeLight(int(light.origin.w * 0.5) - 1, light, i, mod(light.origin.w, 2.0), position, N, vertexNormal, E, NE, diffuse, specular, roughness);
			continue;
		}
#endif /* REND2_RENDMD */
		float attenuation = CalcLightAttenuation(light.radius * light.radius / sqrLightDist);
#ifdef REND2_RENDMD
		if (u_AAA0.x > 0.5 && !flatSabers)
		{	// inverse square, brought to zero at the radius
			float q = sqrLightDist / (light.radius * light.radius), w = clamp(1.0 - q * q, 0.0, 1.0);
			attenuation = 4.5 * w * w / (1.0 + 26.0 * q);
			if (attenuation <= 0.0) continue;
		}
#endif /* REND2_RENDMD */

		#if defined(USE_DSHADOWS)
			vec3 sampleVector = L;
			L /= sqrt(sqrLightDist);
			sampleVector += L * tan(acos(dot(vertexNormal, -L)));
			float distance = getLightDepth(sampleVector, light.radius);
			if (light.origin.w > 0.5)	// 0: no shadow map this frame (r_dlightShadowMax)
				attenuation *= pcfShadow(u_ShadowMap2, L, distance, i);
		#else
			L /= sqrt(sqrLightDist);
		#endif

		float NL = clamp(dot(N, L), 0.0, 1.0);
#ifdef REND2_RENDMD
		if (u_AAA0.x > 0.5 && !flatSabers && u_AAA0.z > 0.0 && attenuation * NL > 0.02)
			attenuation *= AAAContactShadow(position, vertexNormal, L, NL);
		if (u_AAA0.x > 0.5 && !flatSabers && u_SkinParams.w < -0.5)
		{
			vec3 shine, d3 = AAAOrganic(N, vertexNormal, L, E, NE, diffuse, specular, roughness, shine);
			outColor += light.color * attenuation * (d3 + shine);
			continue;
		}
#endif /* REND2_RENDMD */
		#if defined(USE_SPECULARMAP)
		vec3  H  = normalize(L + E);
		float LH = clamp(dot(L, H), 0.0, 1.0);
		float NH = clamp(dot(N, H), 0.0, 1.0);
		float VH = clamp(dot(E, H), 0.0, 1.0);
		vec3 reflectance = diffuse + CalcSpecular(specular, NH, NL, NE, LH, VH, roughness);
		#else
		vec3 reflectance = diffuse;
		#endif
		outColor += light.color * reflectance * attenuation * NL;
	}
	return outColor;
}
#else
vec3 CalcDynamicLightContribution(
	in vec3 position,
	in vec3 N )
{
	vec3 outLight = vec3(0.0);
	for ( int i = 0; i < min(u_NumLights, MAX_DLIGHTS); i++ )
	{
		if ( ( u_LightMask & ( 1 << i ) ) == 0 ) {
			continue;
		}
		Light light = u_Lights[i];
		vec3 L = light.origin.xyz - position;
		float sqrLightDist = dot(L, L);
		float attenuation = CalcLightAttenuation(light.radius * light.radius / sqrLightDist);
		L /= sqrt(sqrLightDist);
		float NL = clamp(dot(N, L), 0.0, 1.0);
		outLight += light.color * attenuation * NL;
	}
	return outLight;
}
#endif

#ifdef REND2_RENDMD

#endif /* REND2_RENDMD */
float luma(vec3 color)
{
	const vec3 weight = vec3(0.2126, 0.7152, 0.0722);
	return dot(color, weight);
}

#ifdef REND2_RENDMD
vec3 AAAView = vec3(0.0, 0.0, 0.0);	// r_aaaDebug 4: red = traced, green = roughness, blue = brightness found

#endif /* REND2_RENDMD */
vec3 CalcIBLContribution(
	in float roughness,
	in vec3 N,
	in vec3 E,
	in vec3 viewOrigin,
	in vec3 viewDir,
	in float NE,
	in vec3 specular,
	in vec3 lighting
)
{
#if defined(PER_PIXEL_LIGHTING) && defined(USE_CUBEMAP) && defined(USE_SPECULARMAP)
	// parallax corrected cubemap (cheaper trick)
	// from http://seblagarde.wordpress.com/2012/09/29/image-based-lighting-approaches-and-parallax-corrected-cubemap/
	vec3 parallax = u_CubeMapInfo.xyz + u_CubeMapInfo.w * viewDir;

	vec3 R = reflect(-E, N) - parallax;
	vec4 cubeLightColor = textureLod(u_CubeMap, R, roughness * ROUGHNESS_MIPS) * u_EnableTextures.w;

#ifdef REND2_RENDMD
	if (u_AAA0.x > 0.5)
	{
		// HDR probe: only pull it towards the light of this spot, it was taken a few steps away
		float here = luma(lighting) / M_PI;
		cubeLightColor.rgb *= clamp(sqrt(max(here, 0.0002) / max(cubeLightColor.a * 0.5, 0.0002)), 0.25, 1.15);
		if (u_AAA0.y > 0.5 && roughness < 0.56)
		{
			vec3 G = cross(dFdx(viewDir), dFdy(viewDir));	// the flat side of the surface, without its normal map
			G *= sign(dot(G, E)) / max(length(G), 1e-12);
			vec3 bumpR = reflect(-E, normalize(mix(G, N, 0.6)));
			vec3 Rs = u_AAA1.y < 0.0 ? reflect(-E, G) : bumpR;	// nothing smooths the edges: neighbours have to agree on hit or miss
			float ja = AAANoise(5.0) * 6.2832, jr = u_AAA1.y < 0.0 ? 0.0 : roughness * roughness * 0.55 * sqrt(AAANoise(9.0));
			vec3 jt = normalize(cross(Rs, abs(Rs.z) < 0.9 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0)));
			Rs = normalize(Rs + (jt * cos(ja) + cross(Rs, jt) * sin(ja)) * jr);
			if (dot(Rs, G) < 0.02) Rs = normalize(Rs + G * (0.04 - dot(Rs, G)));
			vec4 ssr = AAAReflection(viewOrigin - viewDir, G, Rs, bumpR, NE, roughness);
			cubeLightColor.rgb = mix(cubeLightColor.rgb, ssr.rgb, ssr.a);
			AAAView = vec3(ssr.a, roughness, luma(ssr.rgb));
		}
	}
	else
#endif /* REND2_RENDMD */
	// Scale reflection based on current light luminance / max luminance of the cubemap 
	cubeLightColor.rgb *= clamp(luma(lighting) / cubeLightColor.a, 0.0, 1.0);

	// Base BRDF
	#if !defined(USE_CLOTH_BRDF)
		vec2 EnvBRDF = texture(u_EnvBrdfMap, vec2(roughness, NE)).rg;
#ifndef REND2_RENDMD
		return cubeLightColor.rgb * (specular.rgb * EnvBRDF.x + EnvBRDF.y);
#else /* REND2_RENDMD */
		return cubeLightColor.rgb * (specular.rgb * EnvBRDF.x + EnvBRDF.y * (u_AAA0.x > 0.5 ? clamp(luma(specular.rgb) * 16.0, 0.0, 1.0) : 1.0));
#endif /* REND2_RENDMD */
	// Cloth BRDF
	#else
		float EnvBRDF = texture(u_EnvBrdfMap, vec2(roughness, NE)).b;
		return cubeLightColor.rgb * EnvBRDF;
	#endif
#else
	return vec3(0.0);
#endif
}

vec3 CalcNormal( in vec3 vertexNormal, in vec4 vertexTangent, in vec2 texCoords )
{
#if defined(USE_NORMALMAP)
	vec3 biTangent = vertexTangent.w * cross(vertexNormal, vertexTangent.xyz);
	vec3 N = texture(u_NormalMap, texCoords).agb - vec3(0.5);
	N.xy *= u_NormalScale.xy;
	N.z = sqrt(clamp((0.25 - N.x * N.x) - N.y * N.y, 0.0, 1.0));
	N = N.x * vertexTangent.xyz + N.y * biTangent + N.z * vertexNormal;
	return normalize(N);
#else
	return normalize(vertexNormal);
#endif
}

#if defined(USE_SKELETAL_ANIMATION)
// saber slice: back faces of a cut model are only seen through the cut, draw them as molten metal
uniform int u_SliceMolten;
uniform sampler2D u_SliceCapsMap;
uniform sampler2D u_SliceBloodMap;
uniform sampler2D u_SliceGlowMap;

vec4 SliceMoltenColor(float alpha, vec2 uv)
{
	if (u_SliceHeat > 1.5)
	{
		// a metal body (super battle droid, heat + 2): white-hot grey metal that cools to dark steel
		float mheat = clamp(u_SliceHeat - 2.0, 0.0, 1.0);
		float grain;
		if ((u_SliceMolten & 4) != 0)
			grain = 0.7 + 0.6 * dot(texture(u_SliceCapsMap, uv * 3.0).rgb, vec3(0.299, 0.587, 0.114));
		else
			grain = 0.88 + 0.12 * sin(gl_FragCoord.x * 0.37 + gl_FragCoord.y * 0.29) * sin(gl_FragCoord.y * 0.21 - gl_FragCoord.x * 0.13);
		vec3 dark = vec3(0.07, 0.07, 0.075);
		vec3 grey = vec3(0.42, 0.40, 0.39);
		vec3 hot = vec3(1.9, 1.25, 0.75);
		vec3 metal = mheat > 0.5 ? mix(grey, hot, (mheat - 0.5) * 2.0) : mix(dark, grey, mheat * 2.0);
		return vec4(metal * grain, alpha);
	}
	float heat = clamp(u_SliceHeat, 0.0, 1.0);
	if ((u_SliceMolten & 4) != 0)
	{
		// DH's cap images (gfx/effects/saberslice_caps*): charred flesh with a little blood under it,
		// the glowing swirls fade out as the cut cools (same mix as the vanilla saberslice_inside shaders)
		vec2 t = uv * 3.0;
		vec3 caps = texture(u_SliceCapsMap, t).rgb;
		vec3 blood = texture(u_SliceBloodMap, t * 0.75 + vec2(0.31, 0.17)).rgb;
		vec3 glow = texture(u_SliceGlowMap, t).rgb;
		vec3 base = caps * 1.2 + blood * 0.35;
		return vec4(base * (1.0 - 0.4 * heat) + glow * (2.2 * heat), alpha);
	}
	vec3 hot = vec3(2.4, 0.9, 0.2);
	vec3 cool = vec3(0.45, 0.07, 0.015);
	float grain = 0.88 + 0.12 * sin(gl_FragCoord.x * 0.37 + gl_FragCoord.y * 0.29) * sin(gl_FragCoord.y * 0.21 - gl_FragCoord.x * 0.13);
	return vec4(mix(cool, hot, heat) * grain, alpha);
}

// SJE (r_saberSliceFlatCap, u_SliceMolten & 8): a back face seen through a cut is drawn as the flat cap the
// ray passes through on its way in. For a closed body, the view ray from the camera to this fragment entered
// the kept part where it crossed the last cut plane facing the camera; that point is shaded instead, with the
// cut texture laid flat on the plane, so the cut reads as a solid flat face instead of a hollow shell. The
// pixels are the same ones the back faces cover, so no depth or stencil work is needed (the depth stays the
// back face's: other models passing inside the cut body are the only case that could tell).
bool SliceCapPoint(out vec3 capPos, out vec3 capN)
{
	vec3 C = u_ViewOrigin;
	float best = -1.0;
	capN = vec3(0.0, 0.0, 1.0);
	for (int c = 0; c < 4; c++)
	{
		if (c >= u_SliceCount)
			break;
		float sP = var_SliceD[c];
		if (abs(sP) > 500.0)
			continue;	// not a plane cut on this part of the body
		float sC = (dot(u_SlicePlanes[c].xyz, C) - u_SlicePlanes[c].w) * u_SliceSign[c];
		if (sC <= 0.0 || sC - sP < 0.0001)
			continue;	// the camera is on the kept side of this cut: not the face we look through
		float t = sC / (sC - sP);
		if (t > best)
		{
			best = t;
			capN = u_SlicePlanes[c].xyz * u_SliceSign[c];
		}
	}
	capPos = C + (var_SlicePos - C) * clamp(best, 0.0, 1.0);
	capN = normalize(capN);
	return best > 0.0;
}

vec4 SliceCapColor(float alpha, vec2 uv)
{
	vec3 X, N;
	if (!SliceCapPoint(X, N))
		return SliceMoltenColor(alpha, uv);
	vec3 a = normalize(cross(N, abs(N.z) < 0.9 ? vec3(0.0, 0.0, 1.0) : vec3(1.0, 0.0, 0.0)));
	vec3 b = cross(N, a);
	vec4 col = SliceMoltenColor(alpha, vec2(dot(X, a), dot(X, b)) * (1.0 / 40.0));
	// a flat face: a little darker seen edge-on
	col.rgb *= 0.65 + 0.35 * abs(dot(N, normalize(u_ViewOrigin - X)));
	return col;
}

// SJE (r_saberSliceSeam, u_SliceMolten & 16): a glowing cauterised band on the body's own surface along the
// cut edge, hot orange (metal: white hot) fading to nothing as the cut cools
vec3 SliceSeam()
{
	float d = 1000.0;
	for (int c = 0; c < 4; c++)
	{
		if (c >= u_SliceCount)
			break;
		// Only where the plane cuts (2026-12-22): between a bone that is cut away whole and one that is kept the value
		// goes from 1000 to -1000 within a triangle and crosses 0 with no cut there - a line far thinner than a pixel,
		// it showed as glowing dots along the edges of the triangles all over a cut cape.
		float onPlane = (dot(u_SlicePlanes[c].xyz, var_SlicePos) - u_SlicePlanes[c].w) * u_SliceSign[c];
		if (abs(var_SliceD[c] - onPlane) > 1.0)
			continue;
		d = min(d, -var_SliceD[c]);	// distance from the cut on the kept side
	}
	const float width = 1.6;
	if (d >= width)
		return vec3(0.0);
	float k = 1.0 - max(d, 0.0) / width;
	k *= k;
	if (u_SliceHeat > 1.5)
	{
		float mheat = clamp(u_SliceHeat - 2.0, 0.0, 1.0);
		return vec3(2.2, 1.7, 1.2) * (k * mheat);
	}
	float heat = clamp(u_SliceHeat, 0.0, 1.0);
	return mix(vec3(0.6, 0.06, 0.0), vec3(2.8, 1.2, 0.35), heat) * (k * heat);
}
#endif

#ifdef REND2_RENDMD
#if defined(PER_PIXEL_LIGHTING)
// ---------------------------------------------------------------- open worlds (tr_outdoor.cpp)
uniform sampler2DArray u_OutAlb;	// sand, hard clay, dark gravel, sandstone; height in alpha
uniform sampler2DArray u_OutNrm;	// normal xy, roughness, hollows
uniform sampler2D u_OutMacro;		// sky, height of the horizon to the sunset, normal xy
uniform sampler2D u_OutSplat;		// sand, rock, salt pan, town
uniform sampler2D u_OutWash;		// dry river beds
uniform sampler2D u_OutTown;		// sky and distance to walls, fine

float OutN(vec2 p) { return texture(u_OutAlb, vec3(p, 1.0)).a; }
void OutTap(vec2 uv, float layer, float far, inout vec4 a, inout vec4 n, float w)
{	// two sizes of the same picture hide its repetition
	vec2 u2 = mat2(0.8, -0.6, 0.6, 0.8) * uv * 0.187 + 0.37;
	vec4 a1 = texture(u_OutAlb, vec3(uv, layer)), a2 = texture(u_OutAlb, vec3(u2, layer));
	vec4 n1 = texture(u_OutNrm, vec3(uv, layer)), n2 = texture(u_OutNrm, vec3(u2, layer));
	n2.xy = (n2.xy - 0.5) * mat2(0.8, -0.6, 0.6, 0.8) + 0.5;
	float k = mix(0.36, 0.72, far);
	a += w * vec4(mix(a1.rgb, a2.rgb, k), a1.a); n += w * mix(n1, n2, k * 0.8);
}
// P in units, 36 to the metre
void OutGround(vec3 P, vec3 Ng, float dist, bool stone, bool drift, inout vec3 albedo, out vec3 N, out float rough, out float ao, inout float sky, inout float lamp)
{
	vec2 m = (P.xy - u_Out[4].xy) * u_Out[4].z;
	vec4 macro = texture(u_OutMacro, m), splat = texture(u_OutSplat, m); float wash = texture(u_OutWash, m).r;
	vec3 base = Ng;
	if (!stone)
	{
		vec2 b = macro.ba * 2.0 - 1.0;
		vec3 big = vec3(b.x, b.y, sqrt(max(1.0 - dot(b, b), 0.02)));
		base = drift ? Ng : normalize(mix(Ng, big, 0.75));
		sky = min(sky + 0.15, macro.r);
	}
	vec2 t = (P.xy - u_Out[5].xy) * u_Out[5].z; float near = 1.0, tread = 0.0;
	vec2 te = smoothstep(vec2(0.0), vec2(0.04), t) * smoothstep(vec2(0.0), vec2(0.04), 1.0 - t); float town = te.x * te.y;
	if (town > 0.0 && !stone) { vec3 f = texture(u_OutTown, t).rgb; sky = mix(sky, f.r, town); lamp = mix(lamp, pow(f.b, 2.222) * 6.0, town); near = mix(1.0, f.g, town); }
	float slope = 1.0 - base.z, far = smoothstep(400.0, 4000.0, dist);
	float big1 = OutN(P.xy * 0.000090), big2 = OutN(P.yx * 0.00041 + 0.3), big3 = OutN(P.xy * 0.0017 + 0.7);
	float rock = stone ? 1.0 : drift ? 0.0 : clamp(max(splat.g, smoothstep(0.13, 0.26, slope + (big3 - 0.5) * 0.12)), 0.0, 1.0);
	float sand = stone ? smoothstep(0.80, 0.97, base.z) * 0.5 : splat.r * (1.0 - rock);
	float salt = splat.b * (1.0 - rock);
	// the dark stones lie where no water runs and no foot treads
	if (drift) sand = max(sand, smoothstep(0.02, 0.10, slope) * 0.8);
	float patches = smoothstep(0.40, 0.62, big1 * 0.55 + big2 * 0.45 + (big3 - 0.5) * 0.30);
	float gravel = (1.0 - rock) * (1.0 - sand) * (1.0 - splat.b) * (1.0 - splat.a * 0.90) * patches * (1.0 - smoothstep(0.10, 0.55, wash + (big3 - 0.5) * 0.35));
	// streets: pebbles gather between the walls and the trodden middle
	float street = town * splat.a, mid = smoothstep(0.35, 0.95, near + (big3 - 0.5) * 0.35), peb = street * smoothstep(0.46, 0.60, OutN(P.xy * 0.0031 + 0.2) * 0.6 + big2 * 0.4 + (1.0 - mid) * 0.10) * (drift ? 0.35 : 0.85);
	gravel = max(gravel * (1.0 - street), peb * 0.62); sand *= 1.0 - peb * 0.5;
	float clay = max(1.0 - rock - gravel - sand, 0.0);
	vec4 a = vec4(0.0), n = vec4(0.0);
	vec4 w = vec4(sand, clay, gravel, rock); float ws = 0.0;
	vec2 uv = P.xy * 0.0111;
	if (w.x > 0.01) OutTap(uv * 0.9, 0.0, far, a, n, w.x);
	if (w.y > 0.01) OutTap(uv, 1.0, far, a, n, w.y);
	if (w.z > 0.01) OutTap(uv * 1.15, 2.0, far, a, n, w.z);
	vec3 side = vec3(0.0);
	if (w.w > 0.01)
	{	// rock is seen from the side: three ways round, the beds lie flat
		vec3 bw = pow(abs(Ng), vec3(4.0)); bw /= bw.x + bw.y + bw.z; vec3 q = P * (stone ? 0.0062 : 0.0040);
		vec4 ax = vec4(0.0), nx = vec4(0.0), ay = vec4(0.0), ny = vec4(0.0), az = vec4(0.0), nz = vec4(0.0);
		if (bw.x > 0.02) OutTap(q.yz, 3.0, far, ax, nx, 1.0);
		if (bw.y > 0.02) OutTap(q.xz, 3.0, far, ay, ny, 1.0);
		if (bw.z > 0.02) OutTap(q.xy, 3.0, far, az, nz, 1.0);
		a += w.w * (ax * bw.x + ay * bw.y + az * bw.z);
		n += w.w * vec4(0.5, 0.5, nx.z * bw.x + ny.z * bw.y + nz.z * bw.z, nx.w * bw.x + ny.w * bw.y + nz.w * bw.z);
		side = w.w * (vec3(0.0, nx.xy - 0.5) * bw.x + vec3(ny.x - 0.5, 0.0, ny.y - 0.5) * bw.y + vec3(nz.xy - 0.5, 0.0) * bw.z) * 2.0;
	}
	ws = max(w.x + w.y + w.z + w.w, 0.01); a /= ws; n /= ws; side /= ws;
	albedo = a.rgb;
	// colours of the land: beds of cream, tan, rust and dark rock through the hills
	float bed = P.z * 0.0011 + (big2 - 0.5) * 1.5 + (big1 - 0.5) * 3.0, bf = OutN(vec2(bed, 0.13)), bg = OutN(vec2(bed * 0.37 + 0.5, 0.61));
	vec3 beds = mix(vec3(1.0), vec3(1.16, 1.10, 1.02), smoothstep(0.50, 0.72, bf));
	beds = mix(beds, vec3(0.92, 0.62, 0.46), smoothstep(0.55, 0.75, bg) * 0.62);
	beds = mix(beds, vec3(0.50, 0.44, 0.42), smoothstep(0.52, 0.36, bf) * 0.75 * smoothstep(0.35, 0.65, big1));
	albedo *= mix(vec3(1.0), beds, rock * (stone ? 0.55 : 1.0));
	albedo *= mix(vec3(0.90, 0.87, 0.84), vec3(1.10, 1.07, 1.03), big2);
	// pale silt in the beds, salt on the pan
	albedo = mix(albedo, vec3(0.50, 0.40, 0.285) * (0.75 + 0.5 * a.a), smoothstep(0.25, 0.9, wash) * (1.0 - sand) * (1.0 - rock * 0.75) * 0.55 * (1.0 - splat.a));
	albedo = mix(albedo, vec3(0.56, 0.455, 0.345) * (0.70 + 0.6 * a.a), salt * (0.30 + 0.45 * smoothstep(0.35, 0.65, big3 * 0.5 + big2 * 0.5)));
	if (u_Out[3].w > 0.0)
	{	// badlands: pale ribbed hills on one side of the river, on the other dark ones, the varnish of the desert on every quiet slope
		vec2 q = P.xy - vec2(u_Out[1].w, u_Out[2].w); float bad = 1.0 - smoothstep(0.70, 1.0, length(q) / u_Out[3].w + (big2 - 0.5) * 0.3);
		if (bad > 0.0)
		{
			float west = smoothstep(-1500.0, 5200.0, u_Out[5].w - P.x + (big2 - 0.5) * 9000.0), quiet = 1.0 - smoothstep(0.10, 0.45, wash + (big3 - 0.5) * 0.3), g = 0.62 + 0.76 * a.a;
			float fine = OutN(P.xy * 0.0072 + 0.4), dark = west * smoothstep(0.30, 0.50, big3 * 0.45 + big2 * 0.35 + fine * 0.20 + 0.06) * quiet * (1.0 - splat.a);
			vec3 pale = mix(vec3(0.585, 0.455, 0.315), vec3(0.62, 0.40, 0.235), smoothstep(0.52, 0.74, bf) * 0.7) * g;
			vec3 brown = mix(vec3(0.265, 0.178, 0.118), vec3(0.335, 0.190, 0.105), smoothstep(0.5, 0.7, bg)) * g;
			albedo = mix(albedo, mix(pale, brown, west), bad * mix(0.55, 0.75, rock) * (1.0 - splat.a * 0.7));
			albedo = mix(albedo, vec3(0.150, 0.104, 0.076) * (0.55 + 0.9 * a.a), dark * bad * (stone ? 0.55 : 0.80));
			albedo = mix(albedo, vec3(0.53, 0.415, 0.295) * g, bad * smoothstep(0.35, 0.9, wash) * (1.0 - rock * 0.6) * 0.75);
			albedo = mix(albedo, vec3(0.50, 0.385, 0.27) * (0.72 + 0.5 * a.a), bad * smoothstep(0.25, 0.75, splat.a) * (1.0 - rock) * 0.85);	// the road
		}
	}
	// streets: trodden, pale in the middle, drifted sand along the walls
	if (street > 0.0)
	{
		vec3 dust = mix(vec3(0.455, 0.345, 0.235), vec3(0.60, 0.485, 0.36), mid) * (0.72 + 0.56 * a.a) * (0.88 + 0.24 * big2);
		albedo = mix(albedo, dust, street * (1.0 - rock) * mix(0.72, 0.45, peb));
		albedo *= mix(vec3(1.0), vec3(0.80, 0.76, 0.72), street * (1.0 - mid) * smoothstep(0.42, 0.62, OutN(P.xy * 0.006 + 0.5)));	// damp and soot where nobody walks
	}
	float bump = mix(1.0, 0.35, far);
	vec2 d = (n.xy - 0.5) * 2.0 * bump * (1.0 - w.w / ws);
	if (street > 0.0 && dist < 5000.0)
	{	// hollows, ruts and tracks of a street: big soft shapes
		vec2 r1 = textureLod(u_OutNrm, vec3(P.yx * 0.0017, 1.0), 4.0).xy - 0.5, r2 = textureLod(u_OutNrm, vec3(P.xy * 0.0052 + 0.3, 2.0), 3.6).xy - 0.5;
		d += (r1 * 2.6 + r2 * 2.0) * street * (1.0 - smoothstep(2500.0, 5000.0, dist));
	}
	vec3 tx = normalize(vec3(1.0, 0.0, -base.x / max(base.z, 0.2))), ty = normalize(vec3(0.0, 1.0, -base.y / max(base.z, 0.2)));
	N = normalize(base * sqrt(max(1.0 - dot(d, d), 0.1)) + tx * d.x + ty * d.y + side * (stone ? 1.15 : 1.0) * bump);
	rough = n.z; ao = mix(1.0, n.w, 0.85);
}
// walls and things of the old game: relief from their own picture, plaster with cracks and chips close up, the dust of this place
void OutThing(vec3 P, vec3 Ng, float dist, float sky, bool wall, vec2 uv, float high, inout vec3 albedo, inout vec3 N, inout float ao)
{
	float fade = 1.0 - smoothstep(700.0, 2600.0, dist), outside = smoothstep(0.12, 0.5, sky);
	vec3 bw = pow(abs(Ng), vec3(6.0)); bw /= bw.x + bw.y + bw.z;
	vec3 dpx = dFdx(P), dpy = dFdy(P); vec2 dux = dFdx(uv), duy = dFdy(uv);
	if (fade > 0.0)
	{	// light parts of the picture stand out, dark cracks and joints lie deep
		vec2 px = 1.0 / vec2(textureSize(u_DiffuseMap, 0)); vec3 lw = vec3(0.3, 0.55, 0.15); px = max(px, 0.7 * max(abs(dux), abs(duy)));
		float h0 = sqrt(dot(textureGrad(u_DiffuseMap, uv, dux, duy).rgb, lw)), hx = sqrt(dot(textureGrad(u_DiffuseMap, uv + vec2(px.x, 0.0), dux, duy).rgb, lw)), hy = sqrt(dot(textureGrad(u_DiffuseMap, uv + vec2(0.0, px.y), dux, duy).rgb, lw));
		vec3 p2 = cross(dpy, Ng), p1 = cross(Ng, dpx); float side = dot(cross(dpx, dpy), Ng) < 0.0 ? -1.0 : 1.0;
		vec3 T = (p2 * dux.x + p1 * duy.x) * side, B = (p2 * dux.y + p1 * duy.y) * side; float k = inversesqrt(max(dot(T, T), max(dot(B, B), 1e-20)));
		N = normalize(N - (T * (hx - h0) + B * (hy - h0)) * k * (wall ? 2.4 : 1.5) * (1.0 - smoothstep(260.0, 1100.0, dist)));
	}
	float stain = OutN(vec2((P.x + P.y) * 0.0021, P.z * 0.0006)) * 0.6 + OutN(vec2((P.x - P.y) * 0.0006, P.z * 0.0011) + 0.4) * 0.4;
	float grey = dot(albedo, vec3(0.2126, 0.7152, 0.0722));
	// plaster colours of the old pictures: a little paler, sun bleached
	float warm = wall ? smoothstep(0.02, 0.10, albedo.r - albedo.b) * smoothstep(0.03, 0.12, grey) * (1.0 - smoothstep(0.46, 0.60, (albedo.r - albedo.b) / max(albedo.r, 1e-3))) : 0.0;
	albedo = mix(albedo, mix(albedo, mix(vec3(0.63, 0.455, 0.275), vec3(0.66, 0.545, 0.41), smoothstep(0.35, 0.9, Ng.z)) * (0.35 + 1.5 * grey), 0.66), warm * outside);	// ochre walls, bleached tops
	float light = 1.0;
	if (wall)
	{
		vec3 q = P * 0.0127, far = P * 0.0031 + 0.37;
		vec4 g = texture(u_OutAlb, vec3(q.yz, 4.0)) * bw.x + texture(u_OutAlb, vec3(q.xz, 4.0)) * bw.y + texture(u_OutAlb, vec3(q.xy, 4.0)) * bw.z;
		vec4 g2 = texture(u_OutAlb, vec3(far.yz, 4.0)) * bw.x + texture(u_OutAlb, vec3(far.xz, 4.0)) * bw.y + texture(u_OutAlb, vec3(far.xy, 4.0)) * bw.z;
		vec4 g3 = texture(u_OutAlb, vec3(q.yz * 4.3, 1.0)) * bw.x + texture(u_OutAlb, vec3(q.xz * 4.3, 1.0)) * bw.y + texture(u_OutAlb, vec3(q.xy * 4.3, 1.0)) * bw.z;
		vec3 d = g.rgb / vec3(0.496, 0.480, 0.459); d = mix(vec3(dot(d, vec3(0.3, 0.5, 0.2))), d, 0.55);
		albedo *= mix(vec3(1.0), d, 0.85 * max(fade, 0.25)) * mix(1.0, dot(g2.rgb, vec3(0.3333)) * 2.09, 0.55);
		light = mix(1.0, 0.70 + 0.62 * g3.a, 0.5 * (1.0 - smoothstep(120.0, 500.0, dist)));
		if (fade > 0.0)
		{
			vec4 nx = texture(u_OutNrm, vec3(q.yz, 4.0)), ny = texture(u_OutNrm, vec3(q.xz, 4.0)), nz = texture(u_OutNrm, vec3(q.xy, 4.0));
			vec3 s = vec3(0.0, nx.xy - 0.5) * bw.x + vec3(ny.x - 0.5, 0.0, ny.y - 0.5) * bw.y + vec3(nz.xy - 0.5, 0.0) * bw.z;
			nx = texture(u_OutNrm, vec3(q.yz * 4.3, 1.0)); ny = texture(u_OutNrm, vec3(q.xz * 4.3, 1.0)); nz = texture(u_OutNrm, vec3(q.xy * 4.3, 1.0));
			vec3 s2 = vec3(0.0, nx.xy - 0.5) * bw.x + vec3(ny.x - 0.5, 0.0, ny.y - 0.5) * bw.y + vec3(nz.xy - 0.5, 0.0) * bw.z;
			N = normalize(N + (s * 1.9 + s2 * 0.35) * fade);
			ao = mix(1.0, mix(1.0, nx.w * bw.x + ny.w * bw.y + nz.w * bw.z, 0.35), fade);
		}
	}
	albedo *= light * mix(1.0, 0.72 + 0.56 * stain, (wall ? 0.7 : 0.3) * outside);
	if (outside > 0.0 && high < 110.0 && high > -40.0)
	{	// where a wall meets the street: sand clings to it, above that splashes and grime, uneven all along
		float along = dot(P.xy, normalize(vec2(-Ng.y, Ng.x) + 1e-4)), e1 = OutN(vec2(along * 0.0052, 0.37)), e2 = OutN(vec2(along * 0.021, P.z * 0.017 + 0.11));
		float h = high + (e2 - 0.5) * 16.0, foot = 1.0 - smoothstep(2.0, 9.0 + 26.0 * e1, h), grime = (1.0 - smoothstep(10.0, 34.0 + 70.0 * e1, h)) * (wall ? 0.55 : 0.3) * smoothstep(0.25, 0.6, e2 * 0.6 + e1 * 0.5);
		albedo = mix(albedo, albedo * vec3(0.62, 0.55, 0.47), grime * outside);
		albedo = mix(albedo, vec3(0.50, 0.385, 0.265) * (0.68 + 0.6 * OutN(vec2(along, P.z) * 0.02)), foot * 0.85 * outside);
	}
	// dust on everything that lies flat under the sky
	float grain = OutN(P.xy * 0.02);
	albedo = mix(albedo, vec3(0.46, 0.355, 0.245) * (0.7 + 0.6 * grain), smoothstep(0.72, 0.97, Ng.z) * outside * 0.55);
}
float OutSun(vec3 P, float near, float eye)
{	// close: shadow maps. far: does the land hide the sun
	float f = smoothstep(0.80, 0.98, eye / u_Out[0].y), g = smoothstep(0.30, 0.60, eye / u_Out[0].y); if (g <= 0.0) return near;	// mountains far away are not in the shadow maps
	float h = texture(u_OutMacro, (P.xy - u_Out[4].xy) * u_Out[4].z).g * 1.1087 - 0.1;
	float land = smoothstep(-0.025, 0.035, u_Out[0].z - h);
	return mix(near * mix(1.0, land, g), land, f);
}
#endif

#endif /* REND2_RENDMD */
void main()
{
	vec3 viewDir, lightColor, ambientColor;
	vec3 L, N, E;

	vec2 texCoords = var_TexCoords.xy;
	vec2 lmCoords = var_TexCoords.zw;
#ifdef REND2_RENDMD
#if defined(PER_PIXEL_LIGHTING)
	vec3 AAAWorld = u_ViewOrigin - var_ViewDir.xyz;
#else
	vec3 AAAWorld = var_Position;
#endif
#endif /* REND2_RENDMD */
#if defined(PER_PIXEL_LIGHTING)
	// Unpack tangent view direction
	vec3 tangentViewDir = vec3(var_LightDir.w, var_Normal.w, var_ViewDir.w);
	vec2 tex_offset = GetParallaxOffset(texCoords, tangentViewDir);
	texCoords += tex_offset;
#endif

	vec4 diffuse = texture(u_DiffuseMap, texCoords);
#ifndef REND2_RENDMD
	diffuse.a *= var_Color.a;
#else /* REND2_RENDMD */
	if (u_NormalScale.w < -0.5)	// RendSJE: soften the picture (-1 - amount)
		diffuse.rgb = mix(diffuse.rgb, texture(u_DiffuseMap, texCoords, 2.6).rgb, clamp(-1.0 - u_NormalScale.w, 0.0, 1.0));
	bool outThing = u_Out[0].x > 0.5 && u_EnableTextures.x > 7.5;	// the world of an open map: the alpha of its corners is sky, not alpha
	if (!outThing) diffuse.a *= var_Color.a;
#endif /* REND2_RENDMD */
#if defined(USE_ALPHA_TEST)
	if (u_AlphaTestType == ALPHA_TEST_GT0)
	{
		if (diffuse.a == 0.0)
			discard;
	}
	else if (u_AlphaTestType == ALPHA_TEST_LT128)
	{
		if (diffuse.a >= 0.5)
			discard;
	}
	else if (u_AlphaTestType == ALPHA_TEST_GE128)
	{
		if (diffuse.a < 0.5)
			discard;
	}
	else if (u_AlphaTestType == ALPHA_TEST_GE192)
	{
		if (diffuse.a < 0.75)
			discard;
	}
	else if (u_AlphaTestType == ALPHA_TEST_E255)
	{
		if (diffuse.a < 1.00)
			discard;
	}
	else if (u_AlphaTestType == ALPHA_TEST_GE128_A2C || u_AlphaTestType == ALPHA_TEST_GE192_A2C)
	{
		// SJE: alpha-to-coverage - sharpen the alpha around the cut-off so the edge fades over about one pixel
		// and becomes MSAA sample coverage (anti-aliased foliage / fences) instead of a hard jagged discard
		float cutoff = (u_AlphaTestType == ALPHA_TEST_GE128_A2C) ? 0.5 : 0.75;
		diffuse.a = (diffuse.a - cutoff) / max(fwidth(diffuse.a), 0.0001) + 0.5;
		if (diffuse.a <= 0.0)
			discard;
		diffuse.a = clamp(diffuse.a, 0.0, 1.0);
	}
#endif

#if defined(PER_PIXEL_LIGHTING)
	viewDir = var_ViewDir.xyz;
	E = normalize(viewDir);
	L = var_LightDir.xyz;
  #if defined(USE_DELUXEMAP)
	L += (texture(u_DeluxeMap, lmCoords).xyz - vec3(0.5)) * u_EnableTextures.y;
  #endif
	float sqrLightDist = dot(L, L);
#endif

#if defined(USE_LIGHTMAP)
	vec4 lightmapColor = texture(u_LightMap, lmCoords);
#ifdef REND2_RENDMD
	if (u_AAA4.w > 0.5)
		lightmapColor.rgb *= AAARoomDim(AAAWorld);
#endif /* REND2_RENDMD */
#endif

#if defined(PER_PIXEL_LIGHTING)
	float attenuation;

  #if defined(USE_LIGHTMAP)
	lightColor	= lightmapColor.rgb * var_Color.rgb;
	ambientColor = vec3 (0.0);
	attenuation = 1.0;
  #elif defined(USE_LIGHT_VECTOR)
	lightColor	= u_DirectedLight * var_Color.rgb;
	ambientColor = u_AmbientLight * var_Color.rgb;
	attenuation = 1.0;
  #elif defined(USE_LIGHT_VERTEX)
	lightColor	= var_Color.rgb;
	ambientColor = vec3 (0.0);
	attenuation = 1.0;
  #endif

	vec3 vertexNormal = mix(var_Normal.xyz, -var_Normal.xyz, float(gl_FrontFacing)) * u_NormalScale.z;
	N = CalcNormal(vertexNormal, var_Tangent, texCoords);
	L /= sqrt(sqrLightDist);
#ifdef REND2_RENDMD
  #if defined(USE_DELUXEMAP) && defined(USE_LIGHTMAP)
	if (u_AAA4.w > 0.5)
	{
		L = texture(u_DeluxeMap, lmCoords).xyz * 2.0 - 1.0;
		float one = length(L);
		L = normalize(L + vertexNormal * max(1.15 - one, 0.0));
	}
  #endif
#endif /* REND2_RENDMD */

  #if defined(USE_LIGHT_VECTOR)
	// r_ambientCube: directional ambient + floor bounce (world space)
	if (u_AmbientCube[0].w > 0.5)
	{
		vec3 n2 = N * N;
		vec3 cube = n2.x * (N.x > 0.0 ? u_AmbientCube[0].rgb : u_AmbientCube[1].rgb)
		          + n2.y * (N.y > 0.0 ? u_AmbientCube[2].rgb : u_AmbientCube[3].rgb)
		          + n2.z * (N.z > 0.0 ? u_AmbientCube[4].rgb : u_AmbientCube[5].rgb);
		ambientColor = cube * var_Color.rgb;
	}
  #endif

  #if defined(USE_SHADOWMAP)
	vec3 primaryLightDir = normalize(u_PrimaryLightOrigin.xyz);
	float NPL = clamp(dot(N, primaryLightDir), 0.0, 1.0);
	vec3 normalBias = vertexNormal * (1.0 - NPL);
#ifndef REND2_RENDMD
	float shadowValue = sunShadow(u_ViewOrigin, viewDir, normalBias, u_ShadowMap) * NPL;
#else /* REND2_RENDMD */
	float outShade = sunShadow(u_ViewOrigin, viewDir, normalBias, u_ShadowMap);
	float shadowValue = outShade * NPL;
#endif /* REND2_RENDMD */

    #if defined(SHADOWMAP_MODULATE)
	vec3 ambientScale = mix(vec3(1.0), u_PrimaryLightAmbient, u_EnableTextures.z);
#ifdef REND2_RENDMD
    #if defined(USE_LIGHTMAP)
	// the lightmap knows where the sun gets in: indoors its shadow maps would only darken every room by half
	if (u_AAA0.x > 0.5)
		ambientScale = u_AAA4.w > 0.5 ? vec3(1.0) : mix(vec3(1.0), ambientScale * ambientScale, smoothstep(0.10, 0.45, dot(lightmapColor.rgb, vec3(0.2126, 0.7152, 0.0722))));
    #endif
#endif /* REND2_RENDMD */
	lightColor = mix(ambientScale * lightColor, lightColor, shadowValue);
    #endif
  #endif

#ifdef REND2_RENDMD
  #if defined(USE_SHADOWMAP)
	float outSky = 1.0, outRough = 0.9, outAO = 1.0; bool outdoor = false;
	#if defined(USE_LIGHT_VECTOR)
	if (u_Out[0].x > 0.5 && u_AmbientCube[0].w > 0.5)
	{	// people and what they carry
		outdoor = true; L = primaryLightDir;
		lightColor = u_Out[1].rgb * OutSun(AAAWorld, outShade, length(viewDir)) * var_Color.rgb;
	}
	#elif defined(USE_LIGHT_VERTEX) && !defined(USE_LIGHTMAP)
	if (outThing)
	{
		outdoor = true; L = primaryLightDir; outSky = var_Color.a;
		float eye = length(viewDir), lamp = pow(clamp(var_LightDir.x * 0.5 + 0.5, 0.0, 1.0), 2.222) * 6.0;
		vec3 gn = normalize(vertexNormal);
		if (u_EnableTextures.x > 9.5 && u_EnableTextures.x < 12.5 && dot(gn, viewDir) < 0.0) { gn = -gn; N = -N; }	// thin walls have two sides
		if (u_EnableTextures.x < 9.5 || u_EnableTextures.x > 12.5) OutGround(AAAWorld, normalize(vertexNormal), eye, u_EnableTextures.x > 8.5 && u_EnableTextures.x < 9.5, u_EnableTextures.x > 12.5, diffuse.rgb, N, outRough, outAO, outSky, lamp);
		else OutThing(AAAWorld, gn, eye, outSky, u_EnableTextures.x < 10.5, texCoords, var_LightDir.y * 432.0, diffuse.rgb, N, outAO);
		outShade = OutShadow(AAAWorld, gn, primaryLightDir, eye, u_ShadowMap);
		lightColor = u_Out[1].rgb * OutSun(AAAWorld, outShade, eye);
		// by the light of the moon the eye sees little colour
		vec3 dim = mix(vec3(1.0), vec3(dot(diffuse.rgb, vec3(0.3, 0.5, 0.2)) + 0.01) * vec3(0.86, 0.98, 1.12) / (diffuse.rgb + 0.01), 0.72 * smoothstep(1.3, 3.0, u_Out[1].b / max(u_Out[1].r, 1e-4)));
		lightColor *= dim;
		ambientColor = var_Color.rgb * (u_EnableTextures.x < 8.5 ? 1.0 - smoothstep(0.15, 0.6, outSky) : 1.0) + dim * pow(max(outSky, 0.0), 0.8) * mix(u_Out[3].rgb, u_Out[2].rgb, 0.5 + 0.5 * N.z) + vec3(1.0, 0.64, 0.31) * (lamp * u_Out[0].w * (0.75 + 0.25 * dot(N, normalize(vertexNormal))));
		// in narrow shade it is the sunlit walls and streets around that light a place, more than the strip of sky
		ambientColor += dim * u_Out[3].rgb * (1.0 - clamp(outSky, 0.0, 1.0)) * smoothstep(0.02, 0.30, outSky) * (u_EnableTextures.x < 9.5 || u_EnableTextures.x > 12.5 ? 0.62 : 0.28);
		if (u_EnableTextures.x > 11.5 && u_EnableTextures.x < 12.5) ambientColor += vec3(26.0 * u_Out[0].w);	// the glass of a street lamp
	}
	#endif
  #else
	const bool outdoor = false; const float outRough = 0.9, outAO = 1.0;
  #endif

#endif /* REND2_RENDMD */
  #if defined(USE_LIGHTMAP) || defined(USE_LIGHT_VERTEX)
#ifdef REND2_RENDMD
	if (!outdoor)
	{
#endif /* REND2_RENDMD */
	ambientColor = lightColor;
	float surfNL = clamp(dot(vertexNormal, L), 0.0, 1.0);

	// Scale the incoming light to compensate for the baked-in light angle
	// attenuation.
	lightColor /= max(surfNL, 0.25);

	// Recover any unused light as ambient, in case attenuation is over 4x or
	// light is below the surface
	ambientColor = max(ambientColor - lightColor * surfNL, 0.0);
#ifdef REND2_RENDMD
	}
#endif /* REND2_RENDMD */
  #endif

	// Scale lightColor by PI because we need want to have the same output intensity
	// as in vanilla, but we also want correct computation formulas
	// Lambiertian Diffuse divides by PI, so multiply light before to get the same intensity
	// HDR Lightsources are scaled on upload accordingly
	lightColor *= M_PI;

	// Dont scale ambient as we dont compute lambertian diffuse for it
	// We dont compute it because cloth diffuse is dependent on NL
	// So we just skip this. Reconsider this again when more BRDFS are added

	float AO = 1.0;
	#if defined (USE_SSAO)
	vec2 windowTex = gl_FragCoord.xy / r_FBufScale;
	AO = texture(u_SSAOMap, windowTex).r;
	#endif
	float screenAO = AO;	// SSAO only (not the material AO below); not const: AO is a runtime texture value (NVIDIA C1059)

	vec4 specular = vec4(1.0);
	float roughness = 0.99;
  #if defined(USE_SPECULARMAP)
  #if !defined(USE_SPECGLOSS)
	vec4 ORMS = texture(u_SpecularMap, texCoords);
	ORMS.xyzw *= u_SpecularScale.zwxy;

	specular.rgb = mix(vec3(0.08) * ORMS.w, diffuse.rgb, ORMS.z);
	diffuse.rgb *= vec3(1.0 - ORMS.z);

	roughness = mix(0.01, 1.0, ORMS.y);
	AO = min(ORMS.x, AO);
  #else
	specular = texture(u_SpecularMap, texCoords);
	specular.rgb *= u_SpecularScale.xyz;
	roughness = mix(1.0, 0.01, specular.a * (1.0 - u_SpecularScale.w));
  #endif
  #endif
#ifdef REND2_RENDMD
  #if !defined(USE_LIGHT_VECTOR)
	if (outdoor) { specular = vec4(vec3(u_EnableTextures.x < 9.5 || u_EnableTextures.x > 12.5 ? 0.022 : 0.030), 1.0); roughness = u_EnableTextures.x < 9.5 || u_EnableTextures.x > 12.5 ? outRough : 0.82; AO = min(AO, outAO); }
  #endif
#if defined(USE_LIGHTMAP) || defined(USE_LIGHT_VERTEX)
	if (u_AAA3.z > 0.5)
	{	// characters stand on the ground: soft shadows from the light of this spot
		vec2 body = AAABodyShadow(u_ViewOrigin - viewDir, vertexNormal, L);
		ambientColor *= body.x;
		lightColor *= body.x * body.y;
	}
#endif
#endif /* REND2_RENDMD */
	ambientColor *= AO;
  #if defined(USE_SSAO) && (defined(USE_LIGHTMAP) || defined(USE_LIGHT_VERTEX))
	// most of a lightmap is bounced light, so let SSAO darken it too (half strength)
	lightColor *= mix(1.0, screenAO, 0.5);
  #endif

	vec3  H  = normalize(L + E);
	float NE = abs(dot(N, E)) + 1e-5;
	float NL = clamp(dot(N, L), 0.0, 1.0);
	float LH = clamp(dot(L, H), 0.0, 1.0);

#ifdef REND2_RENDMD
	float iblRoughness = roughness;
	if (u_AAA0.x > 0.5)
	{
		// normal maps that shimmer in the distance: turn their spread into roughness (Kaplanyan 2016)
		vec3 nx = dFdx(N), ny = dFdy(N);
		roughness = sqrt(clamp(roughness * roughness + min(0.5 * (dot(nx, nx) + dot(ny, ny)), 0.12), 0.0, 1.0));
		iblRoughness = roughness;
		roughness = max(roughness * roughness, 0.003);	// the light formulas below take alpha
		if (u_AAA0.z > 0.0)
			lightColor *= AAAContactShadow(u_ViewOrigin - viewDir, vertexNormal, L, NL);
	}

#endif /* REND2_RENDMD */
	vec3  Fd = CalcDiffuse(diffuse.rgb, NE, NL, LH, roughness);
	vec3  Fs = vec3(0.0);

  #if defined(USE_SPECULARMAP)
  #if defined(USE_LIGHT_VECTOR)
	float NH = clamp(dot(N, H), 0.0, 1.0);
	float VH = clamp(dot(E, H), 0.0, 1.0);
	Fs = CalcSpecular(specular.rgb, NH, NL, NE, LH, VH, roughness);
  #endif

  #if ((defined(USE_LIGHTMAP) && defined(USE_DELUXEMAP)) || defined(USE_LIGHT_VERTEX)) && defined(r_deluxeSpecular)
	float NH = clamp(dot(N, H), 0.0, 1.0);
	float VH = clamp(dot(E, H), 0.0, 1.0);
	Fs = CalcSpecular(specular.rgb, NH, NL, NE, LH, VH, roughness) * r_deluxeSpecular;
  #endif
  #endif

	vec3 reflectance = Fd + Fs;

#ifndef REND2_RENDMD
	if (u_SkinParams.w > 0.0)
#else /* REND2_RENDMD */
	if (u_AAA0.x > 0.5 && u_SkinParams.w < -0.5)
	{
		vec3 shine, d3 = AAAOrganic(N, vertexNormal, L, E, NE, diffuse.rgb, specular.rgb, roughness, shine);
		out_Color.rgb = lightColor * attenuation * (d3 + shine);
		if (u_SkinParams.w < -2.5)
		{	// every eye in a film holds the light of its key lamp
			vec3 R = reflect(-E, vertexNormal), K = normalize(E + u_ViewUp * 0.62 - u_ViewLeft * 0.42);
			out_Color.rgb += (ambientColor + lightColor * 0.3) * pow(max(dot(R, K), 0.0), 420.0) * 4.0;
		}
	}
	else if (u_SkinParams.w > 0.0)
#endif /* REND2_RENDMD */
	{
		// skin (shader stage keyword "skin r g b wrap"): diffuse lit from a softened normal, and light
		// wrapping past the shadow edge more in red than in green and blue (the warm terminator of real skin)
		vec3 Ns = normalize(mix(N, vertexNormal, 0.35));
		float NLs = dot(Ns, L);
		vec3 w = u_SkinParams.w * u_SkinParams.rgb;
		vec3 wrapNL = clamp((vec3(NLs) + w) / (vec3(1.0) + w), 0.0, 1.0);
		out_Color.rgb  = lightColor * attenuation * (Fd * wrapNL + Fs * NL);
	}
	else
	{
		out_Color.rgb  = lightColor * reflectance * (attenuation * NL);
	}
	out_Color.rgb += ambientColor * diffuse.rgb;

#ifndef REND2_RENDMD
	out_Color.rgb += CalcDynamicLightContribution(roughness, N, E, u_ViewOrigin, viewDir, NE, diffuse.rgb, specular.rgb, vertexNormal);
#else /* REND2_RENDMD */
	vec3 gameLight = vec3(0.0);
	if (FlatSabers())
		gameLight = CalcDynamicLightContribution(iblRoughness, N, E, u_ViewOrigin, viewDir, NE, Painted(diffuse.rgb),
			mix(specular.rgb, Painted(specular.rgb), smoothstep(0.08, 0.2, max(specular.r, max(specular.g, specular.b)))), vertexNormal);
	else
		out_Color.rgb += CalcDynamicLightContribution(roughness, N, E, u_ViewOrigin, viewDir, NE, diffuse.rgb, specular.rgb, vertexNormal);
#endif /* REND2_RENDMD */
#ifndef REND2_RENDMD
	out_Color.rgb += CalcIBLContribution(roughness, N, E, u_ViewOrigin, viewDir, NE, specular.rgb * AO, lightColor + ambientColor);
#else /* REND2_RENDMD */
	out_Color.rgb += CalcIBLContribution(iblRoughness, N, E, u_ViewOrigin, viewDir, NE,
		specular.rgb * (u_AAA0.x > 0.5 ? AAASpecularOcclusion(NE, AO, iblRoughness) * (u_SkinParams.w < -1.5 && u_SkinParams.w > -2.5 ? 0.35 : 1.0) : AO), lightColor + ambientColor);
#endif /* REND2_RENDMD */

  #if defined(USE_PRIMARY_LIGHT)
	vec3  L2   = normalize(u_PrimaryLightOrigin.xyz);
	vec3  H2   = normalize(L2 + E);
	float NL2  = clamp(dot(N,  L2), 0.0, 1.0);
	float L2H2 = clamp(dot(L2, H2), 0.0, 1.0);
	float NH2  = clamp(dot(N,  H2), 0.0, 1.0);
	float VH2  = clamp(dot(E, H), 0.0, 1.0);
	reflectance  = CalcDiffuse(diffuse.rgb, NE, NL2, L2H2, roughness);
	reflectance += CalcSpecular(specular.rgb, NH2, NL2, NE, L2H2, VH2, roughness);

	lightColor = u_PrimaryLightColor;
    #if defined(USE_SHADOWMAP)
	lightColor *= shadowValue;
    #endif

	out_Color.rgb += lightColor * reflectance * NL2;
  #endif
#ifdef REND2_RENDMD
	out_Color.rgb = GameLight(out_Color.rgb, gameLight);
#endif /* REND2_RENDMD */
#else
	lightColor = var_Color.rgb;
  #if defined(USE_LIGHTMAP)
	lightColor *= lightmapColor.rgb;
  #endif
#ifndef REND2_RENDMD
	lightColor += CalcDynamicLightContribution(var_Position, var_Normal);

    out_Color.rgb = diffuse.rgb * lightColor;
#else /* REND2_RENDMD */
	vec3 gameLight = CalcDynamicLightContribution(var_Position, var_Normal);
	if (FlatSabers())
		out_Color.rgb = GameLight(diffuse.rgb * lightColor, gameLight * Painted(diffuse.rgb));
	else
		out_Color.rgb = diffuse.rgb * (lightColor + gameLight);
#endif /* REND2_RENDMD */
#endif

	out_Color.a = diffuse.a;
#if defined(USE_SKELETAL_ANIMATION)
	if (((u_SliceMolten & 3) == 1 && gl_FrontFacing) || ((u_SliceMolten & 3) == 2 && !gl_FrontFacing))
		out_Color = (u_SliceMolten & 8) != 0 ? SliceCapColor(out_Color.a, var_TexCoords.xy) : SliceMoltenColor(out_Color.a, var_TexCoords.xy);
	else if ((u_SliceMolten & 16) != 0)
		out_Color.rgb += SliceSeam();
#endif
#ifndef REND2_RENDMD
	out_Glow = mix(vec4(0.0, 0.0, 0.0, out_Color.a), out_Color, u_EnableTextures.x);
#else /* REND2_RENDMD */
	if (u_AAA0.x > 0.5 && !(u_Out[0].x > 0.5 && u_EnableTextures.x > 7.5))
	{
		if (u_EnableTextures.x < -0.5)
		{	// sky picture: give its bright parts their range back
			float l = dot(out_Color.rgb, vec3(0.2126, 0.7152, 0.0722));
			out_Color.rgb *= 1.1 + 5.0 * l * l * l;
			if (u_AAA3.x > 0.0)	// the pale midday sky of the film
				out_Color.rgb = mix(out_Color.rgb, vec3(0.92, 1.0, 1.06) * dot(out_Color.rgb, vec3(0.2126, 0.7152, 0.0722)), 0.35) * 1.7;
		}
		else
		{	// lights are brighter than white
			float lamp = clamp(u_EnableTextures.x, 0.0, 1.0);
			if (u_EnableTextures.x > 1.5)
			{
				lamp = step(u_AAA4.z, AAAWorld.y);
				out_Color.rgb = mix(out_Color.rgb, vec3(0.75), lamp);
			}
			out_Color.rgb *= 1.0 + (u_AAA0.w - 1.0) * lamp * smoothstep(0.12, 0.75, max(out_Color.r, max(out_Color.g, out_Color.b)));
			if (u_AAA3.x > 0.0 && lamp > 0.0)
				out_Color.rgb *= AAALampTint(AAAWorld);
		}
		if (u_AAA0.x > 1.5)
		{
		#if defined(USE_LIGHTMAP)
			out_Color.rgb = u_AAA0.x > 5.5 ? texture(u_LightMap, lmCoords).rgb :
			#if defined(USE_DELUXEMAP)
				u_AAA0.x > 4.5 ? texture(u_DeluxeMap, lmCoords).rgb * 0.3 :
			#endif
				AAAView * 0.2;
		#else
			out_Color.rgb = AAAView * 0.2;
		#endif
		}
	}
	if (u_AAA0.x > 0.5 && (any(isnan(out_Color)) || any(isinf(out_Color))))
		out_Color = vec4(0.0, 0.0, 0.0, 1.0);
	out_Glow = mix(vec4(0.0, 0.0, 0.0, out_Color.a), out_Color, u_EnableTextures.x > 7.5 && u_Out[0].x > 0.5 ? 0.0 : clamp(u_EnableTextures.x, 0.0, 1.0));
#endif /* REND2_RENDMD */
	out_SsrMask = vec4(u_SsrNoReflect);
}
