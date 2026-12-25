#pragma once
#include "rend_name.h"
// "Cinematic" rend2 path (r_aaa), only on the maps named in r_aaaMaps (default duel_dotf). See tr_aaa.cpp.

// the renderer interfaces of SP and MP differ here
inline cvar_t* RMD_Cvar(const char* name, const char* def, const int flags)
{
#ifdef SP_GAME
	return ri.Cvar_Get(name, def, flags);
#else
	return ri.Cvar_Get(name, def, flags, REND_LOOK_NAME);
#endif
}
inline void RMD_BeginParse()
{
#ifdef SP_GAME
	COM_BeginParseSession();
#else
	COM_BeginParseSession(REND_LOOK_NAME);
#endif
}
inline void RMD_EndParse()
{
#ifdef SP_GAME
	COM_EndParseSession();	// MP has no sessions to end
#endif
}
void		R_AAA_LevelLoadBegin(const char* mapName);
cvar_t*	R_AAA_DlightMode(cvar_t* mode);	// r_dlightMode as this renderer uses it
void		R_AAA_Register();			// cvars; decides whether the map being loaded uses the path
void		R_AAA_Shutdown(bool contextLost);
bool		R_AAA();					// path on for the current map
void		R_AAA_CubemapPass(int begin);
bool		R_AAA_Linear();				// lighting done in linear light
void		R_AAA_LitBody(const trRefEntity_t* ent);	// light on a character near the camera, for the automatic brightness
void		R_AAA_CheckLook();			// once a frame: rmd_preset names a look only while the values are that look's
float		R_AAA_PaintedScale();		// brings a picture to the screen as bright as it was painted, whatever the automatic brightness does
bool		R_AAA_SaberPicture(const shader_t* sh);
bool		R_AAA_FlatSabers();			// blades are the game's pictures (rmd_3dSabers 0)
bool		R_AAA_BladeLayer();			// ... and go on their own layer in this view, finished as rend2 does it
void		R_AAA_BladeDrawn();
void		R_AAA_Rend2Tone(float* exposure, float* white);	// how rend2 would show this scene
void		R_AAA_FogColor(vec4_t color);	// the map's fog for the shaders
float		R_AAA_ToLinear(float v);	// display value -> linear, unchanged when the path is off
int			R_AAA_ShaderKind(const char* name);	// 1 plasma, 2 its glass, 3 light strip (scene.cfg)
bool		R_AAA_DropStage(const shaderStage_t* stage, const char* shaderName);
void		R_AAA_LoadOutdoor();
void		R_AAA_LoadBake();			// rendmd/<map>/light.rmd: lightmaps, vertex light, light volume
bool		R_AAA_BakeActive();
bool		R_AAA_BakeVertex(int vertex, float* rgb);
bool		R_AAA_BakeEntity(const vec3_t point, trRefEntity_t* ent);
void		R_AAA_Body(const vec3_t bounds, const vec4_t* spheres, int count);	// a character this frame
void		R_AAA_Sabers(trRefdef_t* rd);	// finds the blades in the scene, replaces their pictures and light
image_t*	R_AAA_LavaImage();
void		R_AAA_FindLava(const world_t* w);
bool		R_AAA_HidePoly(const shader_t* sh);
bool		R_AAA_PickShadows(trRefdef_t* rd);
bool		R_AAA_Film();				// the rooms are lit like the film
float		R_AAA_LightScale();			// strength of dynamic lights, 1 when the path is off
void		R_AAA_InitImages(int width, int height, int hdrFormat);
void		R_AAA_InitFBOs();
void		R_AAA_JitterView(viewParms_t* vp);
void		R_AAA_Jitter(vec2_t cur, vec2_t prev);
void		R_AAA_FillCamera(aaaConst_t* out, const viewParms_t* vp, bool mainView);
void		RB_AAA_BindInputs();
bool		RB_AAA_PostProcess(FBO_t* srcFbo, vec4i_t box);
// open worlds (tr_outdoor.cpp)
bool		R_OUT();
GLuint		R_OUT_SkyPicture(int which);	// 0 stars, 1 moon; 0 when there is none
int			R_OUT_Lights(dlight_t* to, int room, const vec3_t eye, int time);	// live lights of the place the camera is in
int			R_OUT_Beams(vec4_t* to, int room, const vec3_t eye);				// its light shafts, steam and haze, 4 vectors each
image_t*	R_OUT_Picture(const char* name, imgType_t type, int flags);	// packed .dds of an open world
int			R_SunMode();	// r_sunlightMode; an open world always has its sun
void		R_OUT_Load(const char* map);
void		R_OUT_LoadWorld(const char* map);
void		R_OUT_Actors(const refdef_t* fd);
void		R_OUT_FreeActors();
void		R_OUT_Dust(const refdef_t* fd, const trRefEntity_t* ents, int count);
int			R_OUT_DustLook(vec4_t* head, vec4_t* whirl, vec4_t* place, float* dense, int room, const vec3_t eye);
bool		R_OUT_Day();
void		R_OUT_Shutdown(bool contextLost);
int			R_OUT_ShaderKind(const char* name);
float		R_OUT_ShadowFar(float usual);
bool		R_OUT_Splits(int level, float* n, float* f);
void		R_OUT_Sun(vec4_t dir);
float		R_OUT_Exposure();
void		R_OUT_Surface(int index, int count, const float* lodbounds);
bool		R_OUT_Vertex(const byte (*color)[4], float* out, uint32_t* night = nullptr);
bool		R_OUT_Map();
bool		R_OUT_Wind(const vec3_t p, int ms, vec3_t wind, float* gust);	// what moves cloth in an open world
bool		R_OUT_Inside(const vec3_t p);
bool		R_OUT_WideKept(const vec3_t eye, const vec3_t sun, float* mvp);
void		R_OUT_WideDrawn(const vec3_t eye, const vec3_t sun, const float* mvp);
bool		R_OUT_Far(int index, const vec3_t bounds[2]);
bool		R_OUT_Entity(const vec3_t p, trRefEntity_t* ent);
void		R_OUT_Fill(vec4_t* o);
void		R_OUT_Air(vec4_t* o, const vec3_t eye);
void		RB_OUT_Bind();
bool		R_AAA_Material(shaderStage_t* stage, const char* diffuseName, int flags, int* defs);
