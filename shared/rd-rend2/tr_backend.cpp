/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
#include "tr_local.h"
#include "q_profile.h"
#include "tr_allocator.h"
#include "glext.h"
#include <algorithm>

backEndData_t* backEndData;
backEndState_t	backEnd;

static float	s_flipMatrix[16] = {
	// convert from our coordinate system (looking down X)
	// to OpenGL's coordinate system (looking down -Z)
	0, 0, -1, 0,
	-1, 0, 0, 0,
	0, 1, 0, 0,
	0, 0, 0, 1
};

/*
** GL_Bind
*/
void GL_Bind(image_t* image)
{
	int texnum = 0;

	if (!image)
	{
		// (a shader whose image did not load, drawn every frame: named once, for developers)
		static const shader_t* null_image_shader;
		if (ri.Cvar_VariableIntegerValue("developer") && tess.shader != null_image_shader)
		{
			null_image_shader = tess.shader;
			ri.Printf(PRINT_WARNING, S_COLOR_YELLOW "GL_Bind: NULL image in shader %s\n", tess.shader ? tess.shader->name : "?");
		}
		texnum = tr.defaultImage->texnum;
	}
	else
	{
		texnum = image->texnum;
	}

	if (r_nobind->integer && tr.dlightImage)
	{// performance evaluation option
		texnum = tr.dlightImage->texnum;
	}

	if (glState.currenttextures[glState.currenttmu] != texnum)
	{
		if (image)
		{
			image->frameUsed = tr.frameCount;
		}
		glState.currenttextures[glState.currenttmu] = texnum;

		if (image && (image->flags & IMGFLAG_CUBEMAP))
		{
			qglBindTexture(GL_TEXTURE_CUBE_MAP, texnum);
		}
		else if (image && (image->flags & IMGFLAG_3D))
		{
			qglBindTexture(GL_TEXTURE_3D, texnum);
		}
		else if (image && (image->flags & IMGFLAG_2D_ARRAY))
		{
			qglBindTexture(GL_TEXTURE_2D_ARRAY, texnum);
		}
		else
		{
			qglBindTexture(GL_TEXTURE_2D, texnum);
		}
	}
}

/*
** GL_SelectTexture
*/
void GL_SelectTexture(int unit)
{
	if (glState.currenttmu == unit)
	{
		return;
	}

	if (!(unit >= 0 && unit <= 31))
		ri.Error(ERR_DROP, "GL_SelectTexture: unit = %i", unit);

	qglActiveTexture(GL_TEXTURE0 + unit);

	glState.currenttmu = unit;
}

/*
** GL_BindToTMU
*/
void GL_BindToTMU(image_t* image, int tmu)
{
	int		texnum = 0;

	if (!image)
		texnum = 0;
	else
		texnum = image->texnum;

	if (glState.currenttextures[tmu] != texnum) {
		GL_SelectTexture(tmu);
		if (image)
			image->frameUsed = tr.frameCount;
		glState.currenttextures[tmu] = texnum;

		if (image && (image->flags & IMGFLAG_CUBEMAP))
			qglBindTexture(GL_TEXTURE_CUBE_MAP, texnum);
		else if (image && (image->flags & IMGFLAG_3D))
			qglBindTexture(GL_TEXTURE_3D, texnum);
		else if (image && (image->flags & IMGFLAG_2D_ARRAY))
			qglBindTexture(GL_TEXTURE_2D_ARRAY, texnum);
		else
			qglBindTexture(GL_TEXTURE_2D, texnum);
	}
}

/*
** GL_Cull
*/
void GL_Cull(int cullType) {
	if (glState.faceCulling == cullType) {
		return;
	}

	if (backEnd.projection2D)
		cullType = CT_TWO_SIDED;

	if (cullType == CT_TWO_SIDED)
	{
		if (glState.faceCulling != CT_TWO_SIDED)
			qglDisable(GL_CULL_FACE);
	}
	else
	{
		qboolean cullFront = (qboolean)(cullType == CT_FRONT_SIDED);

		if (glState.faceCulling == CT_TWO_SIDED)
			qglEnable(GL_CULL_FACE);

		qglCullFace(cullFront ? GL_FRONT : GL_BACK);
	}

	glState.faceCulling = cullType;
}

void GL_DepthRange(float min, float max)
{
	if (glState.minDepth == min && glState.maxDepth == max)
	{
		return;
	}

	qglDepthRange(min, max);
	glState.minDepth = min;
	glState.maxDepth = max;
}

/*
** GL_State
**
** This routine is responsible for setting the most commonly changed state
** in Q3.
*/
void GL_State(uint32_t stateBits)
{
	uint32_t diff = stateBits ^ glState.glStateBits;

	if (!diff)
	{
		return;
	}

	//
	// check depthFunc bits
	//
	if (diff & GLS_DEPTHFUNC_BITS)
	{
		if (stateBits & GLS_DEPTHFUNC_EQUAL)
		{
			qglDepthFunc(GL_EQUAL);
		}
		else if (stateBits & GLS_DEPTHFUNC_GREATER)
		{
			qglDepthFunc(GL_GREATER);
		}
		else if (stateBits & GLS_DEPTHFUNC_LESS)
		{
			qglDepthFunc(GL_LESS);
		}
		else
		{
			qglDepthFunc(GL_LEQUAL);
		}
	}

	//
	// check blend bits
	//
	if (diff & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS))
	{
		GLenum srcFactor = GL_ONE, dstFactor = GL_ONE;

		if (stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS))
		{
			switch (stateBits & GLS_SRCBLEND_BITS)
			{
			case GLS_SRCBLEND_ZERO:
				srcFactor = GL_ZERO;
				break;
			case GLS_SRCBLEND_ONE:
				srcFactor = GL_ONE;
				break;
			case GLS_SRCBLEND_DST_COLOR:
				srcFactor = GL_DST_COLOR;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_COLOR:
				srcFactor = GL_ONE_MINUS_DST_COLOR;
				break;
			case GLS_SRCBLEND_SRC_ALPHA:
				srcFactor = GL_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_SRC_ALPHA:
				srcFactor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_SRCBLEND_DST_ALPHA:
				srcFactor = GL_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ONE_MINUS_DST_ALPHA:
				srcFactor = GL_ONE_MINUS_DST_ALPHA;
				break;
			case GLS_SRCBLEND_ALPHA_SATURATE:
				srcFactor = GL_SRC_ALPHA_SATURATE;
				break;
			default:
				ri.Error(ERR_DROP, "GL_State: invalid src blend state bits");
				break;
			}

			switch (stateBits & GLS_DSTBLEND_BITS)
			{
			case GLS_DSTBLEND_ZERO:
				dstFactor = GL_ZERO;
				break;
			case GLS_DSTBLEND_ONE:
				dstFactor = GL_ONE;
				break;
			case GLS_DSTBLEND_SRC_COLOR:
				dstFactor = GL_SRC_COLOR;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_COLOR:
				dstFactor = GL_ONE_MINUS_SRC_COLOR;
				break;
			case GLS_DSTBLEND_SRC_ALPHA:
				dstFactor = GL_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA:
				dstFactor = GL_ONE_MINUS_SRC_ALPHA;
				break;
			case GLS_DSTBLEND_DST_ALPHA:
				dstFactor = GL_DST_ALPHA;
				break;
			case GLS_DSTBLEND_ONE_MINUS_DST_ALPHA:
				dstFactor = GL_ONE_MINUS_DST_ALPHA;
				break;
			default:
				ri.Error(ERR_DROP, "GL_State: invalid dst blend state bits");
				break;
			}

			if (!glState.blend)
			{
				qglEnable(GL_BLEND);
				glState.blend = true;
			}
			qglBlendFunc(srcFactor, dstFactor);
		}
		else
		{
			if (glState.blend)
			{
				qglDisable(GL_BLEND);
				glState.blend = false;
			}
		}
	}

	//
	// check colormasks
	//
	if (diff & (GLS_COLORMASK_BITS | GLS_COLORMASK_BUF1))
	{
		if (stateBits & GLS_COLORMASK_BITS)
		{
			qglColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		}
		else if (stateBits & GLS_COLORMASK_BUF1)
		{
			qglColorMaski(0, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
			qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		}
		else
		{
			qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			if (tr.ssrMaskImage)
				qglColorMaski(2, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); // r_ssr material mask (Jace 2026-11-04)
#ifdef REND2_RENDMD
			qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
#endif /* REND2_RENDMD */
		}
	}

	//
	// check stenciltest
	//
	if (diff & GLS_STENCILTEST_ENABLE)
	{
		if (stateBits & GLS_STENCILTEST_ENABLE)
		{
			qglEnable(GL_STENCIL_TEST);
		}
		else
		{
			qglDisable(GL_STENCIL_TEST);
		}
	}

	//
	// check depthmask
	//
	if (diff & GLS_DEPTHMASK_TRUE)
	{
		if (stateBits & GLS_DEPTHMASK_TRUE)
		{
			qglDepthMask(GL_TRUE);
		}
		else
		{
			qglDepthMask(GL_FALSE);
		}
	}

	if (diff & GLS_DEPTH_CLAMP)
	{
		if (stateBits & GLS_DEPTH_CLAMP)
		{
			qglEnable(GL_DEPTH_CLAMP);
		}
		else
		{
			qglDisable(GL_DEPTH_CLAMP);
		}
	}

	//
	// fill/line mode
	//
	if (diff & GLS_POLYMODE_LINE)
	{
		if (stateBits & GLS_POLYMODE_LINE)
		{
			qglPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		}
		else
		{
			qglPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}
	}

	//
	// depthtest
	//
	if (diff & GLS_DEPTHTEST_DISABLE)
	{
		if (stateBits & GLS_DEPTHTEST_DISABLE)
		{
			qglDisable(GL_DEPTH_TEST);
		}
		else
		{
			qglEnable(GL_DEPTH_TEST);
		}
	}

	if (diff & GLS_POLYGON_OFFSET_FILL)
	{
		if (stateBits & GLS_POLYGON_OFFSET_FILL)
		{
			qglEnable(GL_POLYGON_OFFSET_FILL);
		}
		else
		{
			qglDisable(GL_POLYGON_OFFSET_FILL);
		}
	}

	// SJE: alpha-to-coverage (set by RB_IterateStagesGeneric for cut-out stages, see r_ext_alpha_to_coverage)
	if (diff & GLS_ALPHA_TO_COVERAGE)
	{
		if (stateBits & GLS_ALPHA_TO_COVERAGE)
		{
			qglEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
		}
		else
		{
			qglDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
		}
	}

	glState.glStateBits = stateBits;
}

void GL_VertexAttribPointers(
	size_t numAttributes,
	vertexAttribute_t* attributes)
{
	assert(attributes != nullptr || numAttributes == 0);

	uint32_t newAttribs = 0;
	for (size_t i = 0; i < numAttributes; i++)
	{
		vertexAttribute_t& attrib = attributes[i];
		vertexAttribute_t& currentAttrib = glState.currentVaoAttribs[attrib.index];

		newAttribs |= (1 << attrib.index);
		if (memcmp(&currentAttrib, &attrib, sizeof(currentAttrib)) == 0)
		{
			// No change
			continue;
		}

		R_BindVBO(attrib.vbo);
		if (attrib.integerAttribute)
		{
			qglVertexAttribIPointer(attrib.index,
				attrib.numComponents,
				attrib.type,
				attrib.stride,
				BUFFER_OFFSET(attrib.offset));
		}
		else
		{
			qglVertexAttribPointer(attrib.index,
				attrib.numComponents,
				attrib.type,
				attrib.normalize,
				attrib.stride,
				BUFFER_OFFSET(attrib.offset));
		}

		if (currentAttrib.stepRate != attrib.stepRate)
			qglVertexAttribDivisor(attrib.index, attrib.stepRate);

		currentAttrib = attrib;
	}

	uint32_t diff = newAttribs ^ glState.vertexAttribsState;
	if (diff)
	{
		for (int i = 0, j = 1; i < ATTR_INDEX_MAX; i++, j <<= 1)
		{
			// FIXME: Use BitScanForward?
			if (diff & j)
			{
				if (newAttribs & j)
					qglEnableVertexAttribArray(i);
				else
					qglDisableVertexAttribArray(i);
			}
		}

		glState.vertexAttribsState = newAttribs;
	}
}

void GL_DrawIndexed(
	GLenum primitiveType,
	int numIndices,
	GLenum indexType,
	size_t offset,
	int numInstances,
	int baseVertex)
{
	assert(numInstances > 0);
	qglDrawElementsInstancedBaseVertex(
		primitiveType,
		numIndices,
		indexType,
		BUFFER_OFFSET(offset),
		numInstances,
		baseVertex);
}

void GL_MultiDrawIndexed(
	GLenum primitiveType,
	int* numIndices,
	glIndex_t** offsets,
	int numDraws)
{
	assert(numDraws > 0);
	qglMultiDrawElements(
		primitiveType,
		numIndices,
		GL_INDEX_TYPE,
		(const GLvoid**)offsets,
		numDraws);
}

void GL_Draw(GLenum primitiveType, int firstVertex, int numVertices, int numInstances)
{
	assert(numInstances > 0);
	qglDrawArraysInstanced(primitiveType, firstVertex, numVertices, numInstances);
}

void GL_SetProjectionMatrix(matrix_t matrix)
{
	Matrix16Copy(matrix, glState.projection);
	Matrix16Multiply(glState.projection, glState.modelview, glState.modelviewProjection);
}

void GL_SetModelviewMatrix(matrix_t matrix)
{
	Matrix16Copy(matrix, glState.modelview);
	Matrix16Multiply(glState.projection, glState.modelview, glState.modelviewProjection);
}

void GL_SetViewportAndScissor(int viewportX, int viewportY, int viewportWidth, int viewportHeight)
{
	if (glState.viewportOrigin[0] == viewportX &&
		glState.viewportOrigin[1] == viewportY &&
		glState.viewportSize[0] == viewportWidth &&
		glState.viewportSize[1] == viewportHeight)
		return;

	qglViewport(viewportX, viewportY, viewportWidth, viewportHeight);
	qglScissor(viewportX, viewportY, viewportWidth, viewportHeight);

	glState.viewportOrigin[0] = viewportX;
	glState.viewportOrigin[1] = viewportY;
	glState.viewportSize[0] = viewportWidth;
	glState.viewportSize[1] = viewportHeight;
}

/*
================
RB_Hyperspace

A player has predicted a teleport, but hasn't arrived yet
================
*/
static void RB_Hyperspace(void) {
	float c = (backEnd.refdef.time & 255) / 255.0f;
	vec4_t v = { c, c, c, 1.0f };
	qglClearBufferfv(GL_COLOR, 0, v);
}

static void SetViewportAndScissor(void) {
	GL_SetProjectionMatrix(backEnd.viewParms.projectionMatrix);

	// set the window clipping
	GL_SetViewportAndScissor(backEnd.viewParms.viewportX, backEnd.viewParms.viewportY,
		backEnd.viewParms.viewportWidth, backEnd.viewParms.viewportHeight);
}

/*
=================
RB_BeginDrawingView

Any mirrored or portaled views have already been drawn, so prepare
to actually render the visible surfaces for this view
=================
*/
static void RB_BeginDrawingView(void)
{
	PROFILE_ZONE("View setup + clear");
	int clearBits = 0;

	// we will need to change the projection matrix before drawing
	// 2D images again
	backEnd.projection2D = qfalse;

	// FIXME: HUGE HACK: render to the screen fbo if we've already postprocessed the frame and aren't drawing more world
	// drawing more world check is in case of double renders, such as skyportals
	FBO_t* targetFBO = backEnd.viewParms.targetFbo;
	if (backEnd.viewParms.targetFbo == NULL &&
		tr.renderFbo &&
		!(backEnd.framePostProcessed && (backEnd.refdef.rdflags & RDF_NOWORLDMODEL)))
	{
		targetFBO = tr.renderFbo;
	}
	FBO_Bind(targetFBO);

	//
	// set the modelview matrix for the viewer
	//
	SetViewportAndScissor();

	// ensures that depth writes are enabled for the depth clear
	GL_State(GLS_DEFAULT);
	// clear relevant buffers
	clearBits = GL_DEPTH_BUFFER_BIT;

	if (r_clear->integer)
	{
		clearBits |= GL_COLOR_BUFFER_BIT;
	}

	if (r_measureOverdraw->integer || r_shadows->integer == 2)
	{
		clearBits |= GL_STENCIL_BUFFER_BIT;
	}

	if (r_fastsky->integer && !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
	{
		clearBits |= GL_COLOR_BUFFER_BIT;	// FIXME: only if sky shaders have been used
#ifdef _DEBUG
		qglClearColor(0.8f, 0.7f, 0.4f, 1.0f);	// FIXME: get color of sky
#else
		qglClearColor(0.0f, 0.0f, 0.0f, 1.0f);	// FIXME: get color of sky
#endif
	}

	if (
#ifndef REND2_SP
		tr.refdef.rdflags & RDF_AUTOMAP ||
#endif
		(!(backEnd.refdef.rdflags & RDF_NOWORLDMODEL)))
	{
		if (tr.world && tr.world->globalFog)
		{
			const fog_t* fog = tr.world->globalFog;

			clearBits |= GL_COLOR_BUFFER_BIT;
#ifndef REND2_RENDMD
			qglClearColor(fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f);
#else /* REND2_RENDMD */
			vec4_t fogColor = { fog->parms.color[0], fog->parms.color[1], fog->parms.color[2], 1.0f };
			R_AAA_FogColor(fogColor);
			qglClearColor(fogColor[0], fogColor[1], fogColor[2], 1.0f);
#endif /* REND2_RENDMD */
		}
	}

	// dont clear color if we have a skyportal and it has been rendered
	if (tr.world && tr.world->skyboxportal == 1 && !(tr.viewParms.isSkyPortal))
		clearBits &= ~GL_COLOR_BUFFER_BIT;

	if (clearBits > 0 && !(backEnd.viewParms.flags & VPF_NOCLEAR))
		qglClear(clearBits);

	if (backEnd.viewParms.targetFbo == NULL)
	{
		// Clear the glow target
		qglClearBufferfv(GL_COLOR, 1, colorBlack);
	}

	if ((backEnd.refdef.rdflags & RDF_HYPERSPACE))
	{
		RB_Hyperspace();
		return;
	}

	if (clearBits &&
		!(backEnd.viewParms.flags & VPF_NOCLEAR) &&
		!(backEnd.viewParms.flags & VPF_DEPTHSHADOW) &&
		tr.depthVelocityFbo != nullptr)
	{
		FBO_Bind(tr.depthVelocityFbo);
		qglClearBufferfv(GL_COLOR, 0, colorBlack);
	}

	FBO_Bind(targetFBO);

	// we will only draw a sun if there was sky rendered in this view
	backEnd.skyRenderedThisView = qfalse;
	backEnd.skyNumber = 1;

	// clip to the plane of the portal
	if (backEnd.viewParms.isPortal) {
#if 0
		float	plane[4];
		double	plane2[4];

		plane[0] = backEnd.viewParms.portalPlane.normal[0];
		plane[1] = backEnd.viewParms.portalPlane.normal[1];
		plane[2] = backEnd.viewParms.portalPlane.normal[2];
		plane[3] = backEnd.viewParms.portalPlane.dist;

		plane2[0] = DotProduct(backEnd.viewParms.ori.axis[0], plane);
		plane2[1] = DotProduct(backEnd.viewParms.ori.axis[1], plane);
		plane2[2] = DotProduct(backEnd.viewParms.ori.axis[2], plane);
		plane2[3] = DotProduct(plane, backEnd.viewParms.ori.origin) - plane[3];
#endif
		GL_SetModelviewMatrix(s_flipMatrix);
	}

	if (backEnd.viewParms.flags & VPF_POINTSHADOW)
		qglPolygonOffset(r_shadowOffsetFactor->value, r_shadowOffsetUnits->value);
	else
		qglPolygonOffset(r_offsetFactor->value, r_offsetUnits->value);
}

#define	MAC_EVENT_PUMP_MSEC		5

void DrawItemSetVertexAttributes(
	DrawItem& drawItem,
	const vertexAttribute_t* attributes,
	uint32_t count,
	Allocator& allocator)
{
	drawItem.numAttributes = count;
	drawItem.attributes = ojkAllocArray<vertexAttribute_t>(allocator, count);
	if (!drawItem.attributes)
	{
		drawItem.numAttributes = 0; // per-frame memory full (2026-11-01)
		return;
	}
	memcpy(
		drawItem.attributes, attributes, sizeof(*drawItem.attributes) * count);
}

void DrawItemSetSamplerBindings(
	DrawItem& drawItem,
	const SamplerBinding* bindings,
	uint32_t count,
	Allocator& allocator)
{
	drawItem.numSamplerBindings = count;
	drawItem.samplerBindings = ojkAllocArray<SamplerBinding>(allocator, count);
	if (!drawItem.samplerBindings)
	{
		drawItem.numSamplerBindings = 0; // per-frame memory full (2026-11-01)
		return;
	}
	memcpy(
		drawItem.samplerBindings,
		bindings,
		sizeof(*drawItem.samplerBindings) * count);
}

void DrawItemSetUniformBlockBindings(
	DrawItem& drawItem,
	const UniformBlockBinding* bindings,
	uint32_t count,
	Allocator& allocator)
{
	drawItem.numUniformBlockBindings = count;
	drawItem.uniformBlockBindings = ojkAllocArray<UniformBlockBinding>(
		allocator, count);
	if (!drawItem.uniformBlockBindings)
	{
		drawItem.numUniformBlockBindings = 0; // per-frame memory full (2026-11-01)
		return;
	}
	memcpy(
		drawItem.uniformBlockBindings,
		bindings,
		sizeof(*drawItem.uniformBlockBindings) * count);
}

UniformDataWriter::UniformDataWriter()
	: failed(false)
	, shaderProgram(nullptr)
	, scratch(scratchBuffer, sizeof(scratchBuffer), 1)
{}

void UniformDataWriter::Start(shaderProgram_t* sp)
{
	shaderProgram = sp;
}

UniformDataWriter& UniformDataWriter::SetUniformInt(uniform_t uniform, int value)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(int));
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = 1;

	int* data = reinterpret_cast<int*>(header + 1);
	*data = value;

	return *this;
}

UniformDataWriter& UniformDataWriter::SetUniformFloat(uniform_t uniform, float value)
{
	return SetUniformFloat(uniform, &value, 1);
}

UniformDataWriter& UniformDataWriter::SetUniformFloat(uniform_t uniform, float* values, size_t count)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(float) * count);
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = count;
	memcpy(header + 1, values, sizeof(float) * count);

	return *this;
}

UniformDataWriter& UniformDataWriter::SetUniformVec2(uniform_t uniform, float x, float y)
{
	vec2_t values = { x, y };
	return SetUniformVec2(uniform, values);
}

UniformDataWriter& UniformDataWriter::SetUniformVec2(uniform_t uniform, const float* values, size_t count)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(vec2_t) * count);
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = count;
	memcpy(header + 1, values, sizeof(vec2_t) * count);

	return *this;
}

UniformDataWriter& UniformDataWriter::SetUniformVec3(uniform_t uniform, float x, float y, float z)
{
	vec3_t values = { x, y, z };
	return SetUniformVec3(uniform, values);
}

UniformDataWriter& UniformDataWriter::SetUniformVec3(uniform_t uniform, const float* values, size_t count)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(vec3_t) * count);
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = count;
	memcpy(header + 1, values, sizeof(vec3_t) * count);

	return *this;
}

UniformDataWriter& UniformDataWriter::SetUniformVec4(uniform_t uniform, float x, float y, float z, float w)
{
	vec4_t values = { x, y, z, w };
	return SetUniformVec4(uniform, values);
}

UniformDataWriter& UniformDataWriter::SetUniformVec4(uniform_t uniform, const float* values, size_t count)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(vec4_t) * count);
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = count;
	memcpy(header + 1, values, sizeof(vec4_t) * count);

	return *this;
}

UniformDataWriter& UniformDataWriter::SetUniformMatrix4x3(uniform_t uniform, const float* matrix, size_t count)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(float) * 12 * count);
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = count;
	memcpy(header + 1, matrix, sizeof(float) * 12 * count);

	return *this;
}

UniformDataWriter& UniformDataWriter::SetUniformMatrix4x4(uniform_t uniform, const float* matrix, size_t count)
{
	if (shaderProgram->uniforms[uniform] == -1)
		return *this;

	void* memory = scratch.Alloc(sizeof(UniformData) + sizeof(float) * 16 * count);
	if (!memory)
	{
		failed = true;
		return *this;
	}

	UniformData* header = static_cast<UniformData*>(memory);
	header->index = uniform;
	header->numElements = count;
	memcpy(header + 1, matrix, sizeof(float) * 16 * count);

	return *this;
}

UniformData* UniformDataWriter::Finish(Allocator& destHeap)
{
	UniformData* endSentinel = ojkAlloc<UniformData>(scratch);
	if (failed || !endSentinel)
	{
		scratch.Reset(); // 2026-11-01: was left full, so the next item started on a full scratch buffer
		failed = false;
		shaderProgram = nullptr;
		return nullptr;
	}

	endSentinel->index = UNIFORM_COUNT;

	int uniformDataSize = (char*)scratch.Mark() - (char*)scratch.Base();

	// Copy scratch buffer to per-frame heap
	void* finalMemory = destHeap.Alloc(uniformDataSize);
	if (!finalMemory)
	{
		// per-frame memory full: no uniforms for this item instead of a write through a null pointer (2026-11-01)
		scratch.Reset();
		failed = false;
		shaderProgram = nullptr;
		return nullptr;
	}
	if (backEndData && backEndData->currentPass
		&& (char*)backEndData->currentPass >= (char*)finalMemory
		&& (char*)backEndData->currentPass < (char*)finalMemory + uniformDataSize)
	{
		// should never happen: this memory still holds the current draw list (2026-11-01 crash hunt)
		static unsigned lastWarn = 0;
		if (!lastWarn || backEndData->realFrameNumber - lastWarn > 300)
		{
			lastWarn = backEndData->realFrameNumber | 1;
			Com_Printf(S_COLOR_RED "UniformDataWriter: per-frame memory %p handed out over the current draw list %p - please report\n", finalMemory, (void*)backEndData->currentPass);
		}
	}
	UniformData* result = static_cast<UniformData*>(finalMemory);
	memcpy(finalMemory, scratch.Base(), uniformDataSize);
	scratch.Reset();

	failed = false;
	shaderProgram = nullptr;

	return result;
}

SamplerBindingsWriter::SamplerBindingsWriter()
	: scratch()
	, failed(false)
	, count(0)
{}

SamplerBindingsWriter& SamplerBindingsWriter::AddStaticImage(image_t* image, int unit)
{
	SamplerBinding* binding = &scratch[count];
	if (!binding)
	{
		failed = true;
		return *this;
	}

	binding->image = image;
	binding->slot = unit;
	binding->videoMapHandle = NULL_HANDLE;
	++count;

	return *this;
}

SamplerBindingsWriter& SamplerBindingsWriter::AddAnimatedImage(textureBundle_t* bundle, int unit)
{
	int index = 0;

	if ((r_fullbright->integer
		|| tr.refdef.doLAGoggles
		|| tr.refdef.doFullbright)
		&& bundle->isLightmap)
	{
		return AddStaticImage(tr.whiteImage, unit);
	}

	if (bundle->isVideoMap)
	{
		SamplerBinding* binding = &scratch[count];
		if (!binding)
		{
			failed = true;
			return *this;
		}

		binding->image = nullptr;
		binding->slot = unit;
		binding->videoMapHandle = bundle->videoMapHandle + 1;
		++count;

		return *this;
	}

	if (bundle->numImageAnimations <= 1)
	{
		return AddStaticImage(bundle->image[0], unit);
	}

	if (backEnd.currentEntity->e.renderfx & RF_SETANIMINDEX)
	{
		index = backEnd.currentEntity->e.skinNum;
	}
	else
	{
		// it is necessary to do this messy calc to make sure animations line up
		// exactly with waveforms of the same frequency
		index = Q_ftol(tess.shaderTime * bundle->imageAnimationSpeed * FUNCTABLE_SIZE);
		index = Q_max(0, index >> FUNCTABLE_SIZE2);
	}

	if (bundle->oneShotAnimMap)
	{
		index = Q_min(index, bundle->numImageAnimations - 1);
	}
	else
	{
		// loop
		index %= bundle->numImageAnimations;
	}

	return AddStaticImage(bundle->image[index], unit);
}

SamplerBinding* SamplerBindingsWriter::Finish(Allocator& destHeap, uint32_t* numBindings)
{
	if (failed)
	{
		return nullptr;
	}

	SamplerBinding* result = ojkAllocArray<SamplerBinding>(destHeap, count);
	if (!result)
	{
		// per-frame memory full (2026-11-01)
		if (numBindings)
		{
			*numBindings = 0;
		}
		failed = false;
		count = 0;
		return nullptr;
	}

	if (numBindings)
	{
		*numBindings = count;
	}

	memcpy(result, scratch, sizeof(SamplerBinding) * count);
	failed = false;
	count = 0;
	return result;
}

#define RB_PASS_MAGIC 0x50415353u // 'PASS': lets RB_AddDrawItem / RB_SubmitRenderPass spot an overwritten draw list (2026-11-01)
struct Pass
{
	uint32_t magic;
	int maxDrawItems;
	int numDrawItems;
	DrawItem* drawItems;
	uint32_t* sortKeys;
};

static void RB_BindTextures(size_t numBindings, const SamplerBinding* bindings)
{
	for (size_t i = 0; i < numBindings; ++i)
	{
		const SamplerBinding& binding = bindings[i];
		if (binding.videoMapHandle)
		{
			int oldtmu = glState.currenttmu;
			GL_SelectTexture(binding.slot);
			ri.CIN_RunCinematic(binding.videoMapHandle - 1);
			ri.CIN_UploadCinematic(binding.videoMapHandle - 1);
			GL_SelectTexture(oldtmu);
		}
		else
		{
			GL_BindToTMU(binding.image, binding.slot);
		}
	}
}

static void RB_BindUniformBlocks(
	size_t numBindings,
	const UniformBlockBinding* bindings)
{
	for (size_t i = 0; i < numBindings; ++i)
	{
		const UniformBlockBinding& binding = bindings[i];
		if (binding.offset < 0)
			RB_BindUniformBlock(binding.ubo, binding.block, 0);
		else
			RB_BindUniformBlock(binding.ubo, binding.block, binding.offset);
	}
}

// (2026-12-03) Dark squares on effects near bright lights (rend2 only, now and then). Every stage also writes the glow
// attachment (out_Glow: its colour for a glow stage, else black with its alpha), with the stage's own blend. For a
// "filter" blend - GL_DST_COLOR / GL_ONE_MINUS_DST_COLOR source or GL_SRC_COLOR / GL_ONE_MINUS_SRC_COLOR destination,
// the multiply effects like gfx/water/overlay_bubbles or ripple overlays - black in that blend wipes the glow under the
// WHOLE quad (dst * 0), so the bloom of a saber, a light or a glowing effect behind it vanished in a square. Which
// particle an effect picks is random, hence "sometimes". A non-glow stage with a filter blend now leaves the glow
// attachment alone (vanilla has no such buffer: the glow there comes only from glow stages).
static bool RB_FilterBlend(const uint32_t stateBits)
{
	const uint32_t src = stateBits & GLS_SRCBLEND_BITS;
	const uint32_t dst = stateBits & GLS_DSTBLEND_BITS;
	return src == GLS_SRCBLEND_DST_COLOR || src == GLS_SRCBLEND_ONE_MINUS_DST_COLOR
		|| dst == GLS_DSTBLEND_SRC_COLOR || dst == GLS_DSTBLEND_ONE_MINUS_SRC_COLOR;
}

static bool glowWriteOff = false; // the last draw item left the glow attachment's colour mask off

static void RB_SetRenderState(const RenderState& renderState)
{
	GL_Cull(renderState.cullType);
	GL_State(renderState.stateBits);

	{
		const bool off = glState.currentFBO && glState.currentFBO == tr.renderFbo
			&& !(renderState.stateBits & (GLS_COLORMASK_BITS | GLS_COLORMASK_BUF1))
			&& (renderState.noGlowWrite || (!renderState.glowStage && RB_FilterBlend(renderState.stateBits))
#ifdef REND2_RENDMD
				|| (R_AAA_BladeLayer() && !renderState.bladeLayer)	// only the sabers glow the way rend2 does it
#endif /* REND2_RENDMD */
				);
		if (off)
		{
			qglColorMaski(1, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		}
		else if (glowWriteOff && !(renderState.stateBits & GLS_COLORMASK_BITS))
		{
			qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		}
		glowWriteOff = off;
	}

	// r_ssr material mask (Jace 2026-11-04): attachment 2 of the render FBO is written only by opaque colour draws
	// (blended decals / effects / fog keep what the surface under them wrote)
	if (tr.ssrMaskImage && glState.currentFBO && glState.currentFBO == tr.renderFbo)
	{
		// (saber blade cores and glows are blended but add their brightness to it, see RB_SsrMaskBlend, 2026-11-17)
		const GLboolean write = !backEnd.depthFill
			&& !(renderState.stateBits & (GLS_COLORMASK_BITS | GLS_COLORMASK_BUF1))
			&& (renderState.ssrMaskBlend || !(renderState.stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS)))
			? GL_TRUE : GL_FALSE;
		qglColorMaski(2, write, write, write, write);
	}
#ifdef REND2_RENDMD
	if (tr.bladeImage && glState.currentFBO && glState.currentFBO == tr.renderFbo)
	{
		const GLboolean write = renderState.bladeLayer && !backEnd.depthFill && !(renderState.stateBits & (GLS_COLORMASK_BITS | GLS_COLORMASK_BUF1)) ? GL_TRUE : GL_FALSE;
		qglColorMaski(3, write, write, write, write);
	}
#endif /* REND2_RENDMD */
	GL_DepthRange(
		renderState.depthRange.minDepth,
		renderState.depthRange.maxDepth);

	if (renderState.transformFeedback)
	{
		qglEnable(GL_RASTERIZER_DISCARD);
		qglBeginTransformFeedback(GL_POINTS);
	}
}

static void RB_BindTransformFeedbackBuffer(const bufferBinding_t& binding)
{
	if (memcmp(&glState.currentXFBBO, &binding, sizeof(binding)) != 0)
	{
		if (binding.buffer != 0)
			qglBindBufferRange(
				GL_TRANSFORM_FEEDBACK_BUFFER,
				0,
				binding.buffer,
				binding.offset,
				binding.size);
		else
			qglBindBufferBase(GL_TRANSFORM_FEEDBACK_BUFFER, 0, 0);

		glState.currentXFBBO = binding;
	}
}

/*
=====================
Saber slice (tr_saberslice.h)

Sliced ghoul2 entities get their cut planes in the Entity block and their
per bone cut modes in the Bones block. The skeletal programs write one
gl_ClipDistance per cut, so the GPU clips the mesh exactly along the plane.
Back faces are drawn too, as molten metal: through the cut you see the
inside of the model, which looks like the glowing cut face.
=====================
*/
// (2026-12-20) One list for each scene buffer (the frames' buffers times the scenes of a frame), each with room for all
// the entities of a scene. It was one table of 64 places for all of them: with the buffers of two frames alive that is
// 32 cut bodies and pieces in the scene, and whatever came after them was drawn without its cuts - a whole body lying
// over its own pieces ("a second model appears out of thin air"), in and out as the number of entities in the scene
// changed. Measured: 12 battle droids cut are 33 - 34 sliced entities.
struct sliceEntityUbo_t
{
	size_t offset;
	int count;
};
struct sliceSceneUbo_t
{
	GLuint ubo;
	int num;
	int frame; // tr.frameCount when an entity was added last
	qboolean rising; // the offsets rise in the order they were added: the search halves
	sliceEntityUbo_t entities[REFENTITYNUM_WORLD + 1];
};
static sliceSceneUbo_t s_sliceScenes[MAX_FRAMES * MAX_SCENES];
static int s_numSliceEntityUbos = 0; // in all the lists

static sliceSceneUbo_t* RB_SliceScene(const GLuint ubo)
{
	for (sliceSceneUbo_t& scene : s_sliceScenes)
	{
		if (scene.num > 0 && scene.ubo == ubo)
			return &scene;
	}
	return nullptr;
}

static void RB_SliceRegisterEntityUbo(GLuint ubo, size_t offset, int count)
{
	sliceSceneUbo_t* scene = RB_SliceScene(ubo);
	if (!scene)
	{
		// an empty list - or, should none be (a buffer that was made anew is never forgotten), the one filled longest ago
		scene = &s_sliceScenes[0];
		for (sliceSceneUbo_t& other : s_sliceScenes)
		{
			if (other.num <= 0)
			{
				scene = &other;
				break;
			}
			if (other.frame < scene->frame)
				scene = &other;
		}
		s_numSliceEntityUbos -= scene->num > 0 ? scene->num : 0;
		scene->ubo = ubo;
		scene->num = 0;
		scene->rising = qtrue;
	}
	if (scene->num >= (int)ARRAY_LEN(scene->entities))
		return; // (more than a scene has entities)
	if (scene->num > 0 && offset <= scene->entities[scene->num - 1].offset)
		scene->rising = qfalse;
	scene->entities[scene->num].offset = offset;
	scene->entities[scene->num].count = count;
	scene->num++;
	scene->frame = tr.frameCount;
	s_numSliceEntityUbos++;
}

static void RB_SliceForgetEntityUbos(GLuint ubo)
{
	sliceSceneUbo_t* scene = RB_SliceScene(ubo);
	if (scene)
	{
		s_numSliceEntityUbos -= scene->num;
		scene->num = 0;
	}
}

static int RB_SliceCountForDrawItem(const DrawItem& drawItem)
{
	if (!s_numSliceEntityUbos)
		return 0;
	for (uint32_t i = 0; i < drawItem.numUniformBlockBindings; i++)
	{
		const UniformBlockBinding& b = drawItem.uniformBlockBindings[i];
		if (b.block != UNIFORM_BLOCK_ENTITY)
			continue;
		const sliceSceneUbo_t* scene = RB_SliceScene(b.ubo);
		if (!scene)
			return 0;
		const size_t offset = b.offset;
		if (scene->rising)
		{
			int lo = 0, hi = scene->num - 1;
			while (lo <= hi)
			{
				const int mid = (lo + hi) / 2;
				if (scene->entities[mid].offset == offset)
					return scene->entities[mid].count;
				if (scene->entities[mid].offset < offset)
					lo = mid + 1;
				else
					hi = mid - 1;
			}
			return 0;
		}
		for (int j = 0; j < scene->num; j++)
		{
			if (scene->entities[j].offset == offset)
				return scene->entities[j].count;
		}
		return 0;
	}
	return 0;
}

static void GL_SliceClip(int count)
{
	if (glState.sliceClipCount == count)
		return;
	for (int i = 0; i < MAX_SABER_SLICES; i++)
	{
		const bool want = i < count;
		const bool have = i < glState.sliceClipCount;
		if (want && !have)
			qglEnable(GL_CLIP_DISTANCE0 + i);
		else if (!want && have)
			qglDisable(GL_CLIP_DISTANCE0 + i);
	}
	glState.sliceClipCount = count;
}

// SJE saber slice options (shaders generic.glsl / lightall.glsl): 0 = r_saberSliceFlatCap, 1 = r_saberSliceSeam
static int RB_SliceCvar(const int which)
{
	static cvar_t* flatCap = nullptr;
	static cvar_t* seam = nullptr;
	if (!flatCap)
	{
#ifdef REND2_SP
		flatCap = ri.Cvar_Get("r_saberSliceFlatCap", "1", CVAR_ARCHIVE_ND);
		seam = ri.Cvar_Get("r_saberSliceSeam", "1", CVAR_ARCHIVE_ND);
#else
		flatCap = ri.Cvar_Get("r_saberSliceFlatCap", "1", CVAR_ARCHIVE_ND, "Saber cuts: the cut face is drawn as a flat cap (1) or as the inside of the body (0)");
		seam = ri.Cvar_Get("r_saberSliceSeam", "1", CVAR_ARCHIVE_ND, "Saber cuts: glowing band along the cut edge that cools with the cut (1 on, 0 off)");
#endif
	}
	const cvar_t* c = which == 0 ? flatCap : seam;
	return c ? c->integer : 0;
}

static void RB_DrawItems(
	int numDrawItems,
	const DrawItem* drawItems,
	uint32_t* drawOrder)
{
	for (int i = 0; i < numDrawItems; ++i)
	{
		const DrawItem& drawItem = drawItems[drawOrder[i]];

		if (drawItem.ibo != nullptr)
			R_BindIBO(drawItem.ibo);

		GLSL_BindProgram(drawItem.program);

		GL_VertexAttribPointers(drawItem.numAttributes, drawItem.attributes);
		RB_BindTextures(drawItem.numSamplerBindings, drawItem.samplerBindings);
		RB_BindUniformBlocks(
			drawItem.numUniformBlockBindings,
			drawItem.uniformBlockBindings);
		RB_BindTransformFeedbackBuffer(drawItem.transformFeedbackBuffer);

		GLSL_SetUniforms(drawItem.program, drawItem.uniformData);

		RB_SetRenderState(drawItem.renderState);

		// saber slice: clip sliced models along their cut planes, show their inside as molten metal
		if (drawItem.program->sliceClip)
		{
			const int sliceCount = RB_SliceCountForDrawItem(drawItem);
			GL_SliceClip(sliceCount);
			int molten = 0;
			if (sliceCount > 0 && (drawItem.renderState.cullType == CT_FRONT_SIDED ||
				drawItem.renderState.cullType == CT_BACK_SIDED))
			{
				// a closed, one sided surface: the faces that would be culled are only seen through the cut.
				// CT_FRONT_SIDED culls GL_FRONT (Quake winding), so those are the GL front faces;
				// CT_BACK_SIDED (mirrored views / entities) culls GL_BACK.
				GL_Cull(CT_TWO_SIDED);
				molten = (drawItem.renderState.cullType == CT_FRONT_SIDED) ? 1 : 2;
				if (tr.saberSliceImages[0] && tr.saberSliceImages[1] && tr.saberSliceImages[2])
				{
					// the cut face shows DH's cap images (4 = textured)
					GL_BindToTMU(tr.saberSliceImages[0], TB_SLICECAPSMAP);
					GL_BindToTMU(tr.saberSliceImages[1], TB_SLICEBLOODMAP);
					GL_BindToTMU(tr.saberSliceImages[2], TB_SLICEGLOWMAP);
					molten |= 4;
				}
				// SJE: r_saberSliceFlatCap - the faces seen through the cut are shaded as the flat cap (8)
				if (RB_SliceCvar(0))
					molten |= 8;
			}
			// SJE: r_saberSliceSeam - a glowing band along the cut on the body's surface (16)
			if (sliceCount > 0 && RB_SliceCvar(1))
				molten |= 16;
			GLSL_SetUniformInt(drawItem.program, UNIFORM_SLICEMOLTEN, molten);
		}
		else
		{
			GL_SliceClip(0);
		}

		switch (drawItem.draw.type)
		{
		case DRAW_COMMAND_MULTI_INDEXED:
		{
			GL_MultiDrawIndexed(drawItem.draw.primitiveType,
				drawItem.draw.params.multiIndexed.numIndices,
				drawItem.draw.params.multiIndexed.firstIndices,
				drawItem.draw.params.multiIndexed.numDraws);
			break;
		}

		case DRAW_COMMAND_INDEXED:
		{
			GL_DrawIndexed(drawItem.draw.primitiveType,
				drawItem.draw.params.indexed.numIndices,
				drawItem.draw.params.indexed.indexType,
				drawItem.draw.params.indexed.firstIndex,
				drawItem.draw.numInstances,
				drawItem.draw.params.indexed.baseVertex);
			break;
		}

		case DRAW_COMMAND_ARRAYS:
		{
			GL_Draw(
				drawItem.draw.primitiveType,
				drawItem.draw.params.arrays.firstVertex,
				drawItem.draw.params.arrays.numVertices,
				drawItem.draw.numInstances);
			break;
		}

		default:
		{
			assert(!"Invalid or unhandled draw type");
			break;
		}
		}

		if (drawItem.renderState.transformFeedback)
		{
			qglEndTransformFeedback();
			qglDisable(GL_RASTERIZER_DISCARD);
		}
	}

	// saber slice: never leave clip distances on for draws outside this list
	GL_SliceClip(0);

	// nor the glow attachment masked (2026-12-21): the next view's clear of it obeys the colour mask, and GL_State only
	// sets the mask when its own bits change
	if (glowWriteOff)
	{
		qglColorMaski(1, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		glowWriteOff = false;
	}
}

/*
=====================
RB_PassValid

2026-11-01 (SJE MP crash in RB_AddDrawItem while drawing a lightning bolt): the draw list had been
overwritten by uniform data. Check it before use, report once in a while, and skip instead of crashing.
=====================
*/
static bool RB_PassValid(const Pass* pass, const char* where)
{
	if (pass->magic == RB_PASS_MAGIC
		&& pass->numDrawItems >= 0
		&& pass->numDrawItems <= pass->maxDrawItems
		&& pass->drawItems != nullptr
		&& pass->sortKeys != nullptr)
	{
		return true;
	}

	static unsigned lastWarn = 0;
	if (!lastWarn || backEndData->realFrameNumber - lastWarn > 300)
	{
		lastWarn = backEndData->realFrameNumber | 1;
		Com_Printf(S_COLOR_RED "%s: draw list %p was overwritten (magic %08x max %d num %d, memory mark %p) - please report\n",
			where, (const void*)pass, pass->magic, pass->maxDrawItems, pass->numDrawItems, backEndData->perFrameMemory->Mark());
	}
	return false;
}

/*
=====================
RB_AddDrawItem

Adds a draw item to a pass, or draws immediately if no pass is provided.
Replaces assert with a debug print to avoid hard crashes.
=====================
*/
void RB_AddDrawItem(Pass* pass, uint32_t sortKey, const DrawItem& drawItem)
{
	// There will be no pass if we are drawing a 2D object.
	if (pass)
	{
		if (!RB_PassValid(pass, "RB_AddDrawItem"))
		{
			return; // the draw list memory was overwritten: drop the item instead of writing through garbage pointers
		}
		if (pass->numDrawItems >= pass->maxDrawItems)
		{
			// The pass is sized from the number of draw surfaces (x 4 stages), but one surface can add more items
			// than that: the weather surface adds one per weather type per 3x3 chunk (up to 45). In views with few
			// surfaces (t3_byss with weather) the rest were dropped - weather chunks missing (and the debug spam
			// "Ran out of space for pass"). Grow the pass instead: new arrays twice the size from the same per-frame
			// memory (freed with the pass after it is drawn).
			const int newMax = pass->maxDrawItems * 2 + 64;
			DrawItem* newItems = ojkAllocArray<DrawItem>(*backEndData->perFrameMemory, newMax);
			uint32_t* newKeys = newItems ? ojkAllocArray<uint32_t>(*backEndData->perFrameMemory, newMax) : nullptr;
			if (!newItems || !newKeys)
			{
#ifdef _DEBUG
				Com_Printf(S_COLOR_RED"RB_AddDrawItem: Ran out of space for pass (max=%d)\n" S_COLOR_WHITE, pass->maxDrawItems);
#endif
				return;
			}
			memcpy(newItems, pass->drawItems, sizeof(DrawItem) * pass->numDrawItems);
			memcpy(newKeys, pass->sortKeys, sizeof(uint32_t) * pass->numDrawItems);
			pass->drawItems = newItems;
			pass->sortKeys = newKeys;
			pass->maxDrawItems = newMax;
		}

		pass->sortKeys[pass->numDrawItems] = sortKey;
		pass->drawItems[pass->numDrawItems++] = drawItem;
	}
	else
	{
		uint32_t drawOrder[] = { 0 };
		RB_DrawItems(1, &drawItem, drawOrder);
	}
}

static Pass* RB_CreatePass(Allocator& allocator, int capacity)
{
	Pass* pass = ojkAlloc<Pass>(*backEndData->perFrameMemory);
	if (!pass)
	{
		return nullptr; // per-frame memory full: items are drawn straight away instead (2026-11-01)
	}
	*pass = {};
	pass->maxDrawItems = capacity;
	pass->drawItems = ojkAllocArray<DrawItem>(allocator, pass->maxDrawItems);
	pass->sortKeys = ojkAllocArray<uint32_t>(allocator, pass->maxDrawItems);
	if (!pass->drawItems || !pass->sortKeys)
	{
		return nullptr;
	}
	pass->magic = RB_PASS_MAGIC;
	return pass;
}

static void RB_PrepareForEntity(int entityNum, float originalTime)
{
	if (entityNum != REFENTITYNUM_WORLD)
	{
		backEnd.currentEntity = &backEnd.refdef.entities[entityNum];

		backEnd.refdef.floatTime = originalTime - backEnd.currentEntity->e.shaderTime;
	}
	else
	{
		backEnd.currentEntity = &tr.worldEntity;

		backEnd.refdef.floatTime = originalTime;
	}

	// we have to reset the shaderTime as well otherwise image animations on
	// the world (like water) continue with the wrong frame
	tess.shaderTime = backEnd.refdef.floatTime - tess.shader->timeOffset;
}

static void RB_SubmitDrawSurfsForDepthFill(
	drawSurf_t* drawSurfs,
	int numDrawSurfs,
	float originalTime)
{
	shader_t* oldShader = nullptr;
	int oldEntityNum = -1;
	CBoneCache* oldBoneCache = nullptr;

	drawSurf_t* drawSurf = drawSurfs;
	for (int i = 0; i < numDrawSurfs; i++, drawSurf++)
	{
		shader_t* shader = nullptr;
		int cubemapIndex = 0;
		int postRender = 0;
		int entityNum = 0;

		R_DecomposeSort(drawSurf->sort, &entityNum, &shader, &cubemapIndex, &postRender);
		assert(shader != nullptr);
		if (shader == nullptr)
		{
			continue;
		}

		if (shader->sort != SS_OPAQUE || shader->useDistortion || shader->depthPrepass == DEPTHPREPASS_SKIP)
		{
			// Don't draw yet, let's see what's to come
			continue;
		}
#ifdef REND2_RENDMD
		if (entityNum != REFENTITYNUM_WORLD && tr.refdef.entities[entityNum].e.shaderRGBA[3] < 255 && R_IsHologram(&tr.refdef.entities[entityNum]))
		{
			continue;	// see-through: what is behind him has to be drawn
		}
#endif /* REND2_RENDMD */

		if (shader->depthPrepass == DEPTHPREPASS_SIMPLE)
			shader = tr.defaultShader;

		if (*drawSurf->surface == SF_MDX)
		{
			if (((CRenderableSurface*)drawSurf->surface)->boneCache != oldBoneCache)
			{
				RB_EndSurface();
				RB_BeginSurface(shader, 0, 0);
				oldBoneCache = ((CRenderableSurface*)drawSurf->surface)->boneCache;
				tr.animationBoneUboOffset = RB_GetBoneUboOffset((CRenderableSurface*)drawSurf->surface);
				tr.previousAnimationBoneUboOffset = RB_GetPreviousBoneUboOffset((CRenderableSurface*)drawSurf->surface);
			}
		}

		if (shader == oldShader && entityNum == oldEntityNum)
		{
			// fast path, same as previous sort
			rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
			continue;
		}

		// change the tess parameters if needed
		// a "entityMergable" shader is a shader that can have surfaces from
		// seperate entities merged into a single batch, like smoke and blood
		// puff sprites
		if (shader != oldShader ||
			(entityNum != oldEntityNum && !tess.entityMergable))
		{
			if (oldShader != nullptr)
			{
				RB_EndSurface();
			}

			RB_BeginSurface(shader, 0, 0);
			backEnd.pc.c_surfBatches++;
			oldShader = shader;
		}

		// change the modelview matrix if needed
		if (entityNum != oldEntityNum)
		{
			RB_PrepareForEntity(entityNum, originalTime);
			oldEntityNum = entityNum;
		}

		// add the triangles for this surface
		assert(drawSurf->surface != nullptr);
		rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
	}

	// draw the contents of the last shader batch
	if (oldShader != nullptr)
	{
		RB_EndSurface();
	}
}

static void RB_SubmitDrawSurfs(
	drawSurf_t* drawSurfs,
	int numDrawSurfs,
	float originalTime)
{
	shader_t* oldShader = nullptr;
	int oldEntityNum = -1;
	int oldFogNum = -1;
	int oldDlighted = 0;
	int oldPostRender = 0;
	int oldCubemapIndex = -1;
	CBoneCache* oldBoneCache = nullptr;

	drawSurf_t* drawSurf = drawSurfs;
	for (int i = 0; i < numDrawSurfs; i++, drawSurf++)
	{
		shader_t* shader = nullptr;
		int cubemapIndex = 0;
		int postRender = 0;
		int entityNum = 0;
		int fogNum = 0;
		int dlighted = 0;

		R_DecomposeSort(drawSurf->sort, &entityNum, &shader, &cubemapIndex, &postRender);
		assert(shader != nullptr);
		if (shader == nullptr)
		{
			continue;
		}
		fogNum = drawSurf->fogIndex;
		dlighted = drawSurf->dlightBits;

		if (*drawSurf->surface == SF_MDX)
		{
			if (((CRenderableSurface*)drawSurf->surface)->boneCache != oldBoneCache)
			{
				RB_EndSurface();
				RB_BeginSurface(shader, fogNum, cubemapIndex);
				tess.dlightBits = dlighted;
				oldBoneCache = ((CRenderableSurface*)drawSurf->surface)->boneCache;
				tr.animationBoneUboOffset = RB_GetBoneUboOffset((CRenderableSurface*)drawSurf->surface);
				tr.previousAnimationBoneUboOffset = RB_GetPreviousBoneUboOffset((CRenderableSurface*)drawSurf->surface);
			}
		}

		if (shader == oldShader &&
			fogNum == oldFogNum &&
			postRender == oldPostRender &&
			cubemapIndex == oldCubemapIndex &&
			entityNum == oldEntityNum &&
			dlighted == oldDlighted &&
			backEnd.refractionFill == shader->useDistortion)
		{
			// fast path, same as previous sort
			rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
			continue;
		}

		//
		// change the tess parameters if needed
		// a "entityMergable" shader is a shader that can have surfaces from seperate
		// entities merged into a single batch, like smoke and blood puff sprites
		if ((shader != oldShader ||
			fogNum != oldFogNum ||
			dlighted != oldDlighted ||
			postRender != oldPostRender ||
			cubemapIndex != oldCubemapIndex ||
			(entityNum != oldEntityNum && !tess.entityMergable)))
		{
			if (oldShader != nullptr)
			{
				RB_EndSurface();
			}

			RB_BeginSurface(shader, fogNum, cubemapIndex);
			backEnd.pc.c_surfBatches++;
			oldShader = shader;
			oldFogNum = fogNum;
			oldDlighted = dlighted;
			oldPostRender = postRender;
			oldCubemapIndex = cubemapIndex;
			tess.dlightBits = dlighted;
		}

		if (entityNum != oldEntityNum)
		{
			RB_PrepareForEntity(entityNum, originalTime);
			oldEntityNum = entityNum;
		}

		qboolean isDistortionShader = (qboolean)
			((shader->useDistortion == qtrue) || (backEnd.currentEntity && backEnd.currentEntity->e.renderfx & RF_DISTORTION));

		if (backEnd.refractionFill != isDistortionShader)
			continue;

		// add the triangles for this surface
		rb_surfaceTable[*drawSurf->surface](drawSurf->surface);
	}

	// draw the contents of the last shader batch
	if (oldShader != nullptr)
	{
		RB_EndSurface();
	}
}

static void RB_SubmitRenderPass(
	Pass& renderPass,
	Allocator& allocator)
{
	if (!RB_PassValid(&renderPass, "RB_SubmitRenderPass"))
	{
		return;
	}

	uint32_t* drawOrder = ojkAllocArray<uint32_t>(
		allocator, renderPass.numDrawItems);
	if (!drawOrder)
	{
		return; // per-frame memory full (2026-11-01)
	}

	uint32_t numDrawItems = renderPass.numDrawItems;
	for (uint32_t i = 0; i < numDrawItems; ++i)
		drawOrder[i] = i;

	uint32_t* sortKeys = renderPass.sortKeys;
	std::sort(drawOrder, drawOrder + numDrawItems, [sortKeys](uint32_t a, uint32_t b)
		{
			return sortKeys[a] < sortKeys[b];
		});

	RB_DrawItems(renderPass.numDrawItems, renderPass.drawItems, drawOrder);
}

/*
==================
RB_RenderDrawSurfList
==================
*/
static void RB_RenderDrawSurfList(drawSurf_t* drawSurfs, int numDrawSurfs)
{
	/*
	merging surfaces together that share the same shader (e.g. polys, patches)
	upload per frame data - but this might be the same between render passes?

	how about:
		tr.refdef.entities[]

		and .... entityCullInfo_t tr.refdef.entityCullInfo[]
		struct visibleEntity_t
		{
			uint32_t frustumMask; // bitfield of frustums which intersect
			EntityId entityId;
		};

		foreach ghoul2 model:
			transform bones

		foreach visibleEntity:
			upload per frame data

		for polygons:
			merge them, create new surface and upload data

		for patch meshes:
			merge them, create new surface and upload data

	each surface corresponds to something which has all of its gpu data uploaded
	*/

	int estimatedNumShaderStages = (backEnd.viewParms.flags & VPF_DEPTHSHADOW) ? 1 : 4;

	// Prepare memory for the current render pass
	void* allocMark = backEndData->perFrameMemory->Mark();
	if (backEndData->currentPass != nullptr)
	{
		// left over from a pass that never finished (an error part way through): never reuse it (2026-11-01)
		Com_Printf(S_COLOR_YELLOW "RB_RenderDrawSurfList: stale draw list cleared\n");
		backEndData->currentPass = nullptr;
	}
	backEndData->currentPass = RB_CreatePass(
		*backEndData->perFrameMemory, numDrawSurfs * estimatedNumShaderStages + 64);	// + room for the weather surface's items

	// save original time for entity shader offsets
	float originalTime = backEnd.refdef.floatTime;
	FBO_t* fbo = glState.currentFBO;

	backEnd.currentEntity = &tr.worldEntity;
	backEnd.pc.c_surfaces += numDrawSurfs;

	if (backEnd.depthFill)
	{
		R_PushDebugGroup(AL_STAGE, "Depthpass");
		RB_SubmitDrawSurfsForDepthFill(drawSurfs, numDrawSurfs, originalTime);
	}
	else
	{
		R_PushDebugGroup(AL_STAGE, "Mainpass");
		RB_SubmitDrawSurfs(drawSurfs, numDrawSurfs, originalTime);

		// TODO: Find a better place to add the fog cap surface
		if (r_volumetricFog->integer
			&& !(backEnd.viewParms.flags & VPF_DEPTHSHADOW)
			&& !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
			&& !(backEnd.viewParms.isSkyPortal)
			&& tr.world->globalFog
			&& backEnd.framePostProcessed == qfalse
			)
		{
			RB_EndSurface();

			backEnd.currentEntity = &tr.worldEntity;
			RB_BeginSurface(tr.volumetricFogCapShader, tr.world->globalFogIndex, 0);
			vec3_t origin, left, up;
			vec4_t color{};
			VectorCopy4(tr.world->globalFog->color, color);

			float depthToRenderTo = tr.world->globalFog->parms.depthForOpaque;

			const float ymax = depthToRenderTo * tanf(backEnd.viewParms.fovY * M_PI / 360.0f);
			const float xmax = depthToRenderTo * tanf(backEnd.viewParms.fovX * M_PI / 360.0f);

			VectorNormalize(backEnd.viewParms.ori.axis[0]);
			VectorNormalize(backEnd.viewParms.ori.axis[1]);
			VectorNormalize(backEnd.viewParms.ori.axis[2]);

			VectorScale(backEnd.viewParms.ori.axis[1], xmax, left);
			VectorScale(backEnd.viewParms.ori.axis[2], ymax, up);

			VectorMA(
				backEnd.viewParms.ori.origin,
				depthToRenderTo,
				backEnd.viewParms.ori.axis[0],
				origin);

			RB_AddQuadStamp(origin, left, up, colorWhite);
			RB_EndSurface();
		}
	}

	// Do the drawing and release memory
	if (backEndData->currentPass)
	{
		RB_SubmitRenderPass(
			*backEndData->currentPass,
			*backEndData->perFrameMemory);
	}

	backEndData->perFrameMemory->ResetTo(allocMark);
	backEndData->currentPass = nullptr;

	// Reset things to how they were
	backEnd.refdef.floatTime = originalTime;
	FBO_Bind(fbo);
	GL_SetModelviewMatrix(backEnd.viewParms.world.modelViewMatrix);

	if (backEnd.viewParms.viewParmType == VPT_PORTAL || backEnd.viewParms.viewParmType == VPT_SKYPORTAL)
		tr.portalRenderedThisFrame = qtrue;
}

/*
============================================================================

RENDER BACK END FUNCTIONS

============================================================================
*/

/*
================
RB_SetGL2D

================
*/
void	RB_SetGL2D(void) {
	matrix_t matrix;
	int width = 0, height = 0;

	if (backEnd.projection2D && backEnd.last2DFBO == glState.currentFBO)
		return;

	backEnd.projection2D = qtrue;
	backEnd.last2DFBO = glState.currentFBO;

	if (glState.currentFBO)
	{
		width = glState.currentFBO->width;
		height = glState.currentFBO->height;
	}
	else
	{
		width = glConfig.vidWidth;
		height = glConfig.vidHeight;
	}

	// set 2D virtual screen size
	GL_SetViewportAndScissor(0, 0, width, height);

	Matrix16Ortho(0, 640, 480, 0, 0, 1, matrix);
	GL_SetProjectionMatrix(matrix);
	Matrix16Identity(matrix);
	GL_SetModelviewMatrix(matrix);

	GL_State(GLS_DEPTHTEST_DISABLE |
		GLS_SRCBLEND_SRC_ALPHA |
		GLS_DSTBLEND_ONE_MINUS_SRC_ALPHA);

	GL_Cull(CT_TWO_SIDED);

	// set time for 2D shaders
	backEnd.refdef.time = ri.Milliseconds();
	backEnd.refdef.floatTime = backEnd.refdef.time * 0.001f;

	// reset color scaling
	backEnd.refdef.colorScale = 1.0f;
}

/*
=============
RE_StretchRaw

FIXME: not exactly backend
Stretches a raw 32 bit power of 2 bitmap image over the given screen rectangle.
Used for cinematics.
=============
*/
void RE_StretchRaw(const int x, const int y, const int w, const int h, const int cols, const int rows, const byte* data, const int client, const qboolean dirty)
{
	int			i = 0, j = 0;
	int			start = 0, end = 0;
	vec4_t quadVerts[4]; // all set below; no {} (it made /analyze report a NULL dereference, C6011)
	vec2_t texCoords[4]; // all set below; no {} (it made /analyze report a NULL dereference, C6011)

	if (!tr.registered) {
		return;
	}
	R_IssuePendingRenderCommands();

	if (tess.numIndexes) {
		RB_EndSurface();
	}

	// we definately want to sync every frame for the cinematics
	qglFinish();

	start = 0;
	if (r_speeds->integer) {
		start = ri.Milliseconds();
	}

	// make sure rows and cols are powers of 2
	for (i = 0; (1 << i) < cols; i++) {
	}
	for (j = 0; (1 << j) < rows; j++) {
	}
	if ((1 << i) != cols || (1 << j) != rows) {
		ri.Error(ERR_DROP, "Draw_StretchRaw: size not a power of 2: %i by %i", cols, rows);
	}

	RE_UploadCinematic(cols, rows, data, client, dirty);

	if (r_speeds->integer) {
		end = ri.Milliseconds();
		ri.Printf(PRINT_ALL, "qglTexSubImage2D %i, %i: %i msec\n", cols, rows, end - start);
	}

	// FIXME: HUGE hack
	if (!tr.renderFbo || backEnd.framePostProcessed)
	{
		FBO_Bind(NULL);
	}
	else
	{
		FBO_Bind(tr.renderFbo);
	}

	RB_SetGL2D();

	VectorSet4(quadVerts[0], x, y, 0.0f, 1.0f);
	VectorSet4(quadVerts[1], x + w, y, 0.0f, 1.0f);
	VectorSet4(quadVerts[2], x + w, y + h, 0.0f, 1.0f);
	VectorSet4(quadVerts[3], x, y + h, 0.0f, 1.0f);

	VectorSet2(texCoords[0], 0.5f / cols, 0.5f / rows);
	VectorSet2(texCoords[1], (cols - 0.5f) / cols, 0.5f / rows);
	VectorSet2(texCoords[2], (cols - 0.5f) / cols, (rows - 0.5f) / rows);
	VectorSet2(texCoords[3], 0.5f / cols, (rows - 0.5f) / rows);

	GLSL_BindProgram(&tr.textureColorShader[TEXCOLORDEF_USE_VERTICES]);

	GLSL_SetUniformMatrix4x4(&tr.textureColorShader[TEXCOLORDEF_USE_VERTICES], UNIFORM_MODELVIEWPROJECTIONMATRIX, glState.modelviewProjection);
	GLSL_SetUniformVec4(&tr.textureColorShader[TEXCOLORDEF_USE_VERTICES], UNIFORM_COLOR, colorWhite);

	RB_InstantQuad2(quadVerts, texCoords);
}

void RE_UploadCinematic(int cols, int rows, const byte* data, int client, qboolean dirty) {
	GL_Bind(tr.scratchImage[client]);

	// if the scratchImage isn't in the format we want, specify it as a new texture
	if (cols != tr.scratchImage[client]->width || rows != tr.scratchImage[client]->height) {
		tr.scratchImage[client]->width = tr.scratchImage[client]->uploadWidth = cols;
		tr.scratchImage[client]->height = tr.scratchImage[client]->uploadHeight = rows;
		qglTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, cols, rows, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		qglTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	}
	else {
		if (dirty) {
			// otherwise, just subimage upload it so that drivers can tell we are going to be changing
			// it and don't try and do a texture compression
			qglTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, cols, rows, GL_RGBA, GL_UNSIGNED_BYTE, data);
		}
	}
}

/*
=============
RB_SetColor

=============
*/
static const void* RB_SetColor(const void* data) {
	const setColorCommand_t* cmd = nullptr;

	cmd = (const setColorCommand_t*)data;

	// 0..1 like vanilla, which can only pass bytes: an alpha below 0 or above 1 (e.g. from a menu fade) made the blend
	// multiply what is under it, which grew to Inf/NaN in the HDR buffer (posterised MP menus after vid_restart)
	for (int i = 0; i < 4; i++)
	{
		backEnd.color2D[i] = cmd->color[i] < 0.0f ? 0.0f : cmd->color[i] > 1.0f ? 1.0f : cmd->color[i];
	}
	// the dynamic HUD fade is applied when a 2D batch is drawn (RB_HudFadeStage), so quads with a different fade
	// must not share a batch (it only changes when cgame starts and ends the HUD, so this flushes twice a frame at most)
	if (cmd->hudFade != backEnd.hudFade2D && tess.numIndexes)
	{
		RB_EndSurface();
	}
	backEnd.hudFade2D = cmd->hudFade;

	return (const void*)(cmd + 1);
}

/*
=============
RB_StretchPic
=============
*/
// A full screen effect (RB_InstantQuad) leaves tess.useInternalVBO off but tess.shader as it was. A frame that began with the picture
// the last one ended with then went on without RB_BeginSurface, and drew from a vertex buffer that is not there while a map loads:
// crash in GLSL_VertexAttribsState / CalculateVertexArraysFromVBO, mostly right after a vid_restart
static bool RB_PicNeedsSetup(const shader_t* shader)
{
	return shader != tess.shader || !tess.useInternalVBO;
}

static const void* RB_StretchPic(const void* data) {
	const stretchPicCommand_t* cmd = nullptr;
	shader_t* shader = nullptr;

	cmd = (const stretchPicCommand_t*)data;

	// FIXME: HUGE hack
	if (!tr.renderFbo || backEnd.framePostProcessed)
	{
		FBO_Bind(NULL);
	}
	else
	{
		FBO_Bind(tr.renderFbo);
	}

	RB_SetGL2D();

	shader = cmd->shader;
	shader = (shader->remappedShader) ? shader->remappedShader : shader;
	if (RB_PicNeedsSetup(shader)) {
		if (tess.numIndexes) {
			RB_EndSurface();
		}
		backEnd.currentEntity = &backEnd.entity2D;
		RB_BeginSurface(shader, 0, 0);
	}

	RB_CHECKOVERFLOW(4, 6);
	int numVerts = tess.numVertexes;
	int numIndexes = tess.numIndexes;

	tess.numVertexes += 4;
	tess.numIndexes += 6;

	tess.indexes[numIndexes] = numVerts + 3;
	tess.indexes[numIndexes + 1] = numVerts + 0;
	tess.indexes[numIndexes + 2] = numVerts + 2;
	tess.indexes[numIndexes + 3] = numVerts + 2;
	tess.indexes[numIndexes + 4] = numVerts + 0;
	tess.indexes[numIndexes + 5] = numVerts + 1;

	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 1]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 2]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 3]);

	tess.xyz[numVerts][0] = cmd->x;
	tess.xyz[numVerts][1] = cmd->y;
	tess.xyz[numVerts][2] = 0;

	tess.texCoords[numVerts][0][0] = cmd->s1;
	tess.texCoords[numVerts][0][1] = cmd->t1;

	tess.xyz[numVerts + 1][0] = cmd->x + cmd->w;
	tess.xyz[numVerts + 1][1] = cmd->y;
	tess.xyz[numVerts + 1][2] = 0;

	tess.texCoords[numVerts + 1][0][0] = cmd->s2;
	tess.texCoords[numVerts + 1][0][1] = cmd->t1;

	tess.xyz[numVerts + 2][0] = cmd->x + cmd->w;
	tess.xyz[numVerts + 2][1] = cmd->y + cmd->h;
	tess.xyz[numVerts + 2][2] = 0;

	tess.texCoords[numVerts + 2][0][0] = cmd->s2;
	tess.texCoords[numVerts + 2][0][1] = cmd->t2;

	tess.xyz[numVerts + 3][0] = cmd->x;
	tess.xyz[numVerts + 3][1] = cmd->y + cmd->h;
	tess.xyz[numVerts + 3][2] = 0;

	tess.texCoords[numVerts + 3][0][0] = cmd->s1;
	tess.texCoords[numVerts + 3][0][1] = cmd->t2;

	return (const void*)(cmd + 1);
}

/*
=============
RB_DrawRotatePic
=============
*/
static const void* RB_RotatePic(const void* data)
{
	const rotatePicCommand_t* cmd = nullptr;
	shader_t* shader = nullptr;

	cmd = (const rotatePicCommand_t*)data;

	// FIXME: HUGE hack
	if (!tr.renderFbo || backEnd.framePostProcessed)
	{
		FBO_Bind(NULL);
	}
	else
	{
		FBO_Bind(tr.renderFbo);
	}

	RB_SetGL2D();

	shader = cmd->shader;
	shader = (shader->remappedShader) ? shader->remappedShader : shader;
	if (RB_PicNeedsSetup(shader)) {
		if (tess.numIndexes) {
			RB_EndSurface();
		}
		backEnd.currentEntity = &backEnd.entity2D;
		RB_BeginSurface(shader, 0, 0);
	}

	RB_CHECKOVERFLOW(4, 6);
	int numVerts = tess.numVertexes;
	int numIndexes = tess.numIndexes;

	float angle = DEG2RAD(cmd->a);
	float s = sinf(angle);
	float c = cosf(angle);

	matrix3_t m = {
		{ c, s, 0.0f },
		{ -s, c, 0.0f },
		{ cmd->x + cmd->w, cmd->y, 1.0f }
	};

	tess.numVertexes += 4;
	tess.numIndexes += 6;

	tess.indexes[numIndexes] = numVerts + 3;
	tess.indexes[numIndexes + 1] = numVerts + 0;
	tess.indexes[numIndexes + 2] = numVerts + 2;
	tess.indexes[numIndexes + 3] = numVerts + 2;
	tess.indexes[numIndexes + 4] = numVerts + 0;
	tess.indexes[numIndexes + 5] = numVerts + 1;

	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 1]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 2]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 3]);

	tess.xyz[numVerts][0] = m[0][0] * (-cmd->w) + m[2][0];
	tess.xyz[numVerts][1] = m[0][1] * (-cmd->w) + m[2][1];
	tess.xyz[numVerts][2] = 0;

	tess.texCoords[numVerts][0][0] = cmd->s1;
	tess.texCoords[numVerts][0][1] = cmd->t1;

	tess.xyz[numVerts + 1][0] = m[2][0];
	tess.xyz[numVerts + 1][1] = m[2][1];
	tess.xyz[numVerts + 1][2] = 0;

	tess.texCoords[numVerts + 1][0][0] = cmd->s2;
	tess.texCoords[numVerts + 1][0][1] = cmd->t1;

	tess.xyz[numVerts + 2][0] = m[1][0] * (cmd->h) + m[2][0];
	tess.xyz[numVerts + 2][1] = m[1][1] * (cmd->h) + m[2][1];
	tess.xyz[numVerts + 2][2] = 0;

	tess.texCoords[numVerts + 2][0][0] = cmd->s2;
	tess.texCoords[numVerts + 2][0][1] = cmd->t2;

	tess.xyz[numVerts + 3][0] = m[0][0] * (-cmd->w) + m[1][0] * (cmd->h) + m[2][0];
	tess.xyz[numVerts + 3][1] = m[0][1] * (-cmd->w) + m[1][1] * (cmd->h) + m[2][1];
	tess.xyz[numVerts + 3][2] = 0;

	tess.texCoords[numVerts + 3][0][0] = cmd->s1;
	tess.texCoords[numVerts + 3][0][1] = cmd->t2;

	return (const void*)(cmd + 1);
}

/*
=============
RB_DrawRotatePic2
=============
*/
static const void* RB_RotatePic2(const void* data)
{
	const rotatePicCommand_t* cmd = nullptr;
	shader_t* shader = nullptr;

	cmd = (const rotatePicCommand_t*)data;

	// FIXME: HUGE hack
	if (!tr.renderFbo || backEnd.framePostProcessed)
	{
		FBO_Bind(NULL);
	}
	else
	{
		FBO_Bind(tr.renderFbo);
	}

	RB_SetGL2D();

	shader = cmd->shader;
	shader = (shader->remappedShader) ? shader->remappedShader : shader;
	if (RB_PicNeedsSetup(shader)) {
		if (tess.numIndexes) {
			RB_EndSurface();
		}
		backEnd.currentEntity = &backEnd.entity2D;
		RB_BeginSurface(shader, 0, 0);
	}

	RB_CHECKOVERFLOW(4, 6);
	int numVerts = tess.numVertexes;
	int numIndexes = tess.numIndexes;

	float angle = DEG2RAD(cmd->a);
	float s = sinf(angle);
	float c = cosf(angle);

	matrix3_t m = {
		{ c, s, 0.0f },
		{ -s, c, 0.0f },
		{ cmd->x, cmd->y, 1.0f }
	};

	tess.numVertexes += 4;
	tess.numIndexes += 6;

	tess.indexes[numIndexes] = numVerts + 3;
	tess.indexes[numIndexes + 1] = numVerts + 0;
	tess.indexes[numIndexes + 2] = numVerts + 2;
	tess.indexes[numIndexes + 3] = numVerts + 2;
	tess.indexes[numIndexes + 4] = numVerts + 0;
	tess.indexes[numIndexes + 5] = numVerts + 1;

	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 1]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 2]);
	VectorCopy4(backEnd.color2D, tess.vertexColors[numVerts + 3]);

	tess.xyz[numVerts][0] = m[0][0] * (-cmd->w * 0.5f) + m[1][0] * (-cmd->h * 0.5f) + m[2][0];
	tess.xyz[numVerts][1] = m[0][1] * (-cmd->w * 0.5f) + m[1][1] * (-cmd->h * 0.5f) + m[2][1];
	tess.xyz[numVerts][2] = 0;

	tess.texCoords[numVerts][0][0] = cmd->s1;
	tess.texCoords[numVerts][0][1] = cmd->t1;

	tess.xyz[numVerts + 1][0] = m[0][0] * (cmd->w * 0.5f) + m[1][0] * (-cmd->h * 0.5f) + m[2][0];
	tess.xyz[numVerts + 1][1] = m[0][1] * (cmd->w * 0.5f) + m[1][1] * (-cmd->h * 0.5f) + m[2][1];
	tess.xyz[numVerts + 1][2] = 0;

	tess.texCoords[numVerts + 1][0][0] = cmd->s2;
	tess.texCoords[numVerts + 1][0][1] = cmd->t1;

	tess.xyz[numVerts + 2][0] = m[0][0] * (cmd->w * 0.5f) + m[1][0] * (cmd->h * 0.5f) + m[2][0];
	tess.xyz[numVerts + 2][1] = m[0][1] * (cmd->w * 0.5f) + m[1][1] * (cmd->h * 0.5f) + m[2][1];
	tess.xyz[numVerts + 2][2] = 0;

	tess.texCoords[numVerts + 2][0][0] = cmd->s2;
	tess.texCoords[numVerts + 2][0][1] = cmd->t2;

	tess.xyz[numVerts + 3][0] = m[0][0] * (-cmd->w * 0.5f) + m[1][0] * (cmd->h * 0.5f) + m[2][0];
	tess.xyz[numVerts + 3][1] = m[0][1] * (-cmd->w * 0.5f) + m[1][1] * (cmd->h * 0.5f) + m[2][1];
	tess.xyz[numVerts + 3][2] = 0;

	tess.texCoords[numVerts + 3][0][0] = cmd->s1;
	tess.texCoords[numVerts + 3][0][1] = cmd->t2;

	return (const void*)(cmd + 1);
}

#ifdef REND2_SP
/*
=============
RB_ScissorPic
=============
*/
static const void* RB_Scissor(const void* data)
{
	const scissorCommand_t* cmd;

	cmd = (const scissorCommand_t*)data;

	if (!backEnd.projection2D)
	{
		RB_SetGL2D();
	}

	if (cmd->x >= 0)
	{
		qglScissor(cmd->x, (glConfig.vidHeight - cmd->y - cmd->h), cmd->w, cmd->h);
	}
	else
	{
		qglScissor(0, 0, glConfig.vidWidth, glConfig.vidHeight);
	}

	return (const void*)(cmd + 1);
}
#endif

/*
=============
RB_PrefilterEnvMap
=============
*/

static const void* RB_PrefilterEnvMap(const void* data) {
	const convolveCubemapCommand_t* cmd = (const convolveCubemapCommand_t*)data;

	// finish any 2D drawing if needed
	if (tess.numIndexes)
		RB_EndSurface();

	RB_SetGL2D();

	qglBindTexture(GL_TEXTURE_CUBE_MAP, tr.renderCubeImage->texnum);
	qglGenerateMipmap(GL_TEXTURE_CUBE_MAP);
	qglBindTexture(GL_TEXTURE_CUBE_MAP, 0);

	if (!cmd->cubemap->image)
	{
		GLenum cubemapFormat = GL_RGBA8;
		if (r_hdr->integer)
		{
			cubemapFormat = GL_RGBA16F;
		}
		// FIX ME: Only allocate needed mip level!
		cmd->cubemap->image = R_CreateImage(
			va("*cubeMap%d", cmd->cubemapId),
			NULL,
			CUBE_MAP_SIZE,
			CUBE_MAP_SIZE,
			IMGTYPE_COLORALPHA,
			IMGFLAG_NO_COMPRESSION |
			IMGFLAG_CLAMPTOEDGE |
			IMGFLAG_MIPMAP |
			IMGFLAG_CUBEMAP,
			cubemapFormat);
	}
	assert(cmd->cubemap->image);

	int width = cmd->cubemap->image->width;
	int height = cmd->cubemap->image->height;
	float roughnessMips = (float)CUBE_MAP_ROUGHNESS_MIPS;

	GL_State(GLS_DEPTHTEST_DISABLE);
	GL_Cull(CT_TWO_SIDED);

	vec3_t directLight, ambientLight, direction;
	R_LightForPoint(cmd->cubemap->origin, ambientLight, directLight, direction);
	VectorScale(directLight, 1.0f / 255.0f / r_directedScale->value, directLight);
	VectorScale(ambientLight, 1.0f / 255.0f / r_ambientScale->value, ambientLight);
	const vec3_t lumaVec = { 0.2126f, 0.7152f, 0.0722f };
	float maxLuma = MAX(0.0001f, MAX(DotProduct(directLight, lumaVec), DotProduct(ambientLight, lumaVec)));

	for (int level = 0; level <= CUBE_MAP_ROUGHNESS_MIPS; level++)
	{
		FBO_Bind(tr.filterCubeFbo);
		qglFramebufferTexture(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, cmd->cubemap->image->texnum, level);
		GL_BindToTMU(tr.renderCubeImage, TB_CUBEMAP);
		GLSL_BindProgram(&tr.prefilterEnvMapShader);

		GL_SetViewportAndScissor(0, 0, width, height);

		vec4_t viewInfo{};
		VectorSet4(viewInfo, maxLuma, level, roughnessMips, level / roughnessMips);
		GLSL_SetUniformVec4(&tr.prefilterEnvMapShader, UNIFORM_VIEWINFO, viewInfo);
		RB_InstantTriangle();
		width = width / 2;
		height = height / 2;
	}

	return (const void*)(cmd + 1);
}

static void RB_RenderSSAO()
{
	const float zmax = backEnd.viewParms.zFar;
#ifndef REND2_RENDMD
	const float zmin = r_znear->value;
#else /* REND2_RENDMD */
	const float zmin = backEnd.viewParms.zNear;
#endif /* REND2_RENDMD */
	const vec4_t viewInfo = { zmax / zmin, zmax, 0.0f, 0.0f };
	// r_aoHorizon (KatarnEngine): horizon-based AO; the shader takes it when z/w hold the projection scale
	vec4_t aoViewInfo = { zmax / zmin, zmax, 0.0f, 0.0f };
	if (r_aoHorizon->integer)
	{
		aoViewInfo[2] = backEnd.viewParms.projectionMatrix[0];
		aoViewInfo[3] = backEnd.viewParms.projectionMatrix[5];
	}

	FBO_Bind(tr.quarterFbo[0]);

	GL_SetViewportAndScissor(0, 0, tr.quarterFbo[0]->width, tr.quarterFbo[0]->height);

	GL_State(GLS_DEPTHTEST_DISABLE);

	GLSL_BindProgram(&tr.ssaoShader);

	GL_BindToTMU(tr.hdrDepthImage, TB_COLORMAP);
	GLSL_SetUniformVec4(&tr.ssaoShader, UNIFORM_VIEWINFO, aoViewInfo);

	RB_InstantTriangle();

	FBO_Bind(tr.quarterFbo[1]);

	GL_SetViewportAndScissor(0, 0, tr.quarterFbo[1]->width, tr.quarterFbo[1]->height);

	GLSL_BindProgram(&tr.depthBlurShader[0]);

	GL_BindToTMU(tr.quarterImage[0], TB_COLORMAP);
	GL_BindToTMU(tr.hdrDepthImage, TB_LIGHTMAP);
	GLSL_SetUniformVec4(&tr.depthBlurShader[0], UNIFORM_VIEWINFO, viewInfo);

	RB_InstantTriangle();

	FBO_Bind(tr.screenSsaoFbo);

	GL_SetViewportAndScissor(0, 0, tr.screenSsaoFbo->width, tr.screenSsaoFbo->height);

	GLSL_BindProgram(&tr.depthBlurShader[1]);

	GL_BindToTMU(tr.quarterImage[1], TB_COLORMAP);
	GL_BindToTMU(tr.hdrDepthImage, TB_LIGHTMAP);
	GLSL_SetUniformVec4(&tr.depthBlurShader[1], UNIFORM_VIEWINFO, viewInfo);

	RB_InstantTriangle();
}

static void RB_RenderDepthOnly(drawSurf_t* drawSurfs, int numDrawSurfs)
{
	backEnd.depthFill = qtrue;

	bool needVelocityBuffer =
		!(backEnd.viewParms.flags & VPF_DEPTHSHADOW) &&
		tr.depthVelocityFbo != nullptr;
	FBO_t* oldFbo = glState.currentFBO;
	if (needVelocityBuffer)
	{
		FBO_Bind(tr.depthVelocityFbo);
	}
	else
	{
		qglColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
	}
	RB_RenderDrawSurfList(drawSurfs, numDrawSurfs);
	if (needVelocityBuffer)
		FBO_Bind(oldFbo);

	qglColorMask(
		!backEnd.colorMask[0],
		!backEnd.colorMask[1],
		!backEnd.colorMask[2],
		!backEnd.colorMask[3]);
	backEnd.depthFill = qfalse;

	if (tr.msaaResolveVelocityFbo && needVelocityBuffer)
	{
		FBO_FastBlit(
			tr.depthVelocityFbo, NULL,
			tr.msaaResolveVelocityFbo, NULL,
			GL_COLOR_BUFFER_BIT,
			GL_NEAREST);
	}

	// Only resolve the main pass depth
	if (tr.msaaResolveFbo && backEnd.viewParms.targetFbo == tr.renderFbo)
	{
		FBO_FastBlit(
			tr.renderFbo, NULL,
			tr.msaaResolveFbo, NULL,
			GL_DEPTH_BUFFER_BIT,
			GL_NEAREST);
	}
	else if (tr.renderFbo == NULL)
	{
		// If we're rendering directly to the screen, copy the depth to a texture
		GL_BindToTMU(tr.renderDepthImage, 0);
		qglCopyTexImage2D(
			GL_TEXTURE_2D, 0,
			GL_DEPTH_COMPONENT24, 0,
			0, glConfig.vidWidth,
			glConfig.vidHeight, 0);
	}

#ifndef REND2_RENDMD
	if (R_SsaoActive() &&
#else /* REND2_RENDMD */
	if ((R_SsaoActive() || R_AAA()) &&
#endif /* REND2_RENDMD */
		!(backEnd.viewParms.flags & VPF_DEPTHSHADOW) &&
		!(tr.viewParms.isSkyPortal))
	{
		// need the depth in a texture we can do GL_LINEAR sampling on, so
		// copy it to an HDR image
		FBO_t* oldFbo = glState.currentFBO;
		FBO_FastBlitFromTexture(tr.renderDepthImage, tr.hdrDepthFbo, NULL, NULL, 0);
		FBO_Bind(oldFbo);
#ifdef REND2_RENDMD
		RB_AAA_BindInputs();
#endif /* REND2_RENDMD */
	}
}

static void RB_RenderMainPass(drawSurf_t* drawSurfs, int numDrawSurfs)
{
	if (backEnd.viewParms.flags & VPF_DEPTHSHADOW)
	{
		return;
	}

	// r_ssr material mask (Jace 2026-11-04): start the view with "reflections allowed" everywhere
	const bool ssrMask = tr.ssrMaskImage && glState.currentFBO && glState.currentFBO == tr.renderFbo;
	if (ssrMask)
	{
		const GLfloat zero[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		qglColorMaski(2, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		qglClearBufferfv(GL_COLOR, 2, zero);
#ifdef REND2_RENDMD
		if (tr.bladeImage)
		{
			qglColorMaski(3, GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
			qglClearBufferfv(GL_COLOR, 3, zero);
			qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		}
#endif /* REND2_RENDMD */
	}

	RB_RenderDrawSurfList(drawSurfs, numDrawSurfs);

	if (ssrMask)
	{
		qglColorMaski(2, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE); // sun, flares... never touch it
#ifdef REND2_RENDMD
		qglColorMaski(3, GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
#endif /* REND2_RENDMD */
	}

	if (r_drawSun->integer)
	{
		RB_DrawSun(0.1f, tr.sunShader);
	}

	if (r_drawSunRays->integer)
	{
		FBO_t* oldFbo = glState.currentFBO;
		FBO_Bind(tr.sunRaysFbo);

		qglClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		qglClear(GL_COLOR_BUFFER_BIT);

		tr.sunFlareQueryActive[tr.sunFlareQueryIndex] = qtrue;
		qglBeginQuery(GL_SAMPLES_PASSED, tr.sunFlareQuery[tr.sunFlareQueryIndex]);

		RB_DrawSun(0.3f, tr.sunFlareShader);

		qglEndQuery(GL_SAMPLES_PASSED);

		FBO_Bind(oldFbo);
	}

	// darken down any stencil shadows
	RB_ShadowFinish();

	RB_RenderFlares();
}

static void RB_RenderAllDepthRelatedPasses(drawSurf_t* drawSurfs, int numDrawSurfs)
{
	if (backEnd.refdef.rdflags & RDF_NOWORLDMODEL)
	{
		return;
	}

	if (!r_depthPrepass->integer && !(backEnd.viewParms.flags & VPF_DEPTHSHADOW))
	{
		return;
	}

	FBO_t* oldFbo = glState.currentFBO;

	if (backEnd.viewParms.flags & VPF_DEPTHCLAMP)
	{
		qglEnable(GL_DEPTH_CLAMP);
	}

	RB_RenderDepthOnly(drawSurfs, numDrawSurfs);

	if (R_SsaoActive() &&
		!(backEnd.viewParms.flags & VPF_DEPTHSHADOW) &&
		!(tr.viewParms.isSkyPortal))
	{
		RB_RenderSSAO();
	}

	// reset viewport and scissor
	FBO_Bind(oldFbo);
	SetViewportAndScissor();

	if (backEnd.viewParms.flags & VPF_DEPTHCLAMP)
	{
		qglDisable(GL_DEPTH_CLAMP);
	}
}

static void RB_UpdateCameraConstants(gpuFrame_t* frame)
{
	for (int i = 0; i < tr.numCachedViewParms; i++)
	{
		backEnd.viewParms = tr.cachedViewParms[i];
		const float zmax = tr.cachedViewParms[i].zFar;
		const float zmin = tr.cachedViewParms[i].zNear;

		const float ymax = zmax * tanf(backEnd.viewParms.fovY * M_PI / 360.0f);
		const float xmax = zmax * tanf(backEnd.viewParms.fovX * M_PI / 360.0f);

		vec3_t viewBasis[3]{};

		VectorNormalize(tr.cachedViewParms[i].ori.axis[0]);
		VectorNormalize(tr.cachedViewParms[i].ori.axis[1]);
		VectorNormalize(tr.cachedViewParms[i].ori.axis[2]);

		VectorScale(tr.cachedViewParms[i].ori.axis[0], zmax, viewBasis[0]);
		VectorScale(tr.cachedViewParms[i].ori.axis[1], xmax, viewBasis[1]);
		VectorScale(tr.cachedViewParms[i].ori.axis[2], ymax, viewBasis[2]);

		CameraBlock cameraBlock = {};
		Matrix16Multiply(
			tr.cachedViewParms[i].projectionMatrix,
			tr.cachedViewParms[i].world.modelViewMatrix,
			cameraBlock.viewProjectionMatrix);
		VectorSet4(cameraBlock.viewInfo, zmax / zmin, zmax, 0.0f, 0.0f);
		VectorCopy(viewBasis[0], cameraBlock.viewForward);
		VectorCopy(viewBasis[1], cameraBlock.viewLeft);
		VectorCopy(viewBasis[2], cameraBlock.viewUp);
		VectorCopy(tr.cachedViewParms[i].ori.origin, cameraBlock.viewOrigin);

#ifdef REND2_RENDMD
		R_AAA_FillCamera(&cameraBlock.aaa, &tr.cachedViewParms[i],
			backEnd.viewParms.viewParmType == VPT_MAIN && !tr.cachedViewParms[i].targetFbo && !(tr.refdef.rdflags & RDF_NOWORLDMODEL));

#endif /* REND2_RENDMD */
		if (backEnd.viewParms.viewParmType == VPT_MAIN && frame->currentScene == 0)
			memcpy(frame->viewProjectionMatrix, cameraBlock.viewProjectionMatrix, sizeof(matrix_t));

		tr.cameraUboOffsets[tr.cachedViewParms[i].currentViewParm] = RB_AppendConstantsData(
			frame, &cameraBlock, sizeof(cameraBlock));
	}
}

static void RB_UpdateTemporalConstants(gpuFrame_t* frame, gpuFrame_t* previousFrame)
{
	if (tr.depthVelocityFbo == nullptr || !frame || !previousFrame)
	{
		tr.temporalInfoUboOffset = -1;
		return;
	}

	TemporalBlock tempBlock = {};
	memcpy(tempBlock.previousViewProjectionMatrix, previousFrame->viewProjectionMatrix, sizeof(matrix_t));
	tempBlock.previousTime = previousFrame->time;

#ifndef REND2_RENDMD
	if (r_smaa->integer == 2)
#else /* REND2_RENDMD */
	if (r_smaa->integer == 2 && !R_AAA())
#endif /* REND2_RENDMD */
	{
		const vec2_t jitterPos[2] =
		{
			{ 0.25f, -.25f },
			{ -.25f, 0.25f }
		};
		// element-wise instead of VectorCopy2 (the macro made /analyze report a NULL dereference, C6011)
		const int jitterCur = backEndData->realFrameNumber % 2;
		const int jitterPrev = (backEndData->realFrameNumber + 1) % 2;
		tempBlock.currentJitter[0] = jitterPos[jitterCur][0];
		tempBlock.currentJitter[1] = jitterPos[jitterCur][1];
		tempBlock.previousJitter[0] = jitterPos[jitterPrev][0];
		tempBlock.previousJitter[1] = jitterPos[jitterPrev][1];
	}
#ifdef REND2_RENDMD
	else if (R_AAA())
	{
		R_AAA_Jitter(tempBlock.currentJitter, tempBlock.previousJitter);
	}
#endif /* REND2_RENDMD */
	tr.temporalInfoUboOffset = RB_AppendConstantsData(
		frame, &tempBlock, sizeof(tempBlock));
}

static void RB_UpdateSceneConstants(gpuFrame_t* frame, const trRefdef_t* refdef)
{
	SceneBlock sceneBlock = {};
	VectorCopy4(refdef->sunDir, sceneBlock.primaryLightOrigin);
	VectorCopy(refdef->sunAmbCol, sceneBlock.primaryLightAmbient);
	VectorCopy(refdef->sunCol, sceneBlock.primaryLightColor);
	if (tr.world != nullptr)
		sceneBlock.globalFogIndex = tr.world->globalFogIndex - 1;
	else
		sceneBlock.globalFogIndex = -1;
	sceneBlock.currentTime = refdef->floatTime;
	sceneBlock.frameTime = refdef->frameTime;
#ifdef REND2_RENDMD
	// like the camera above: only the world counts. A menu or HUD model after it has another clock, and the grass then
	// seemed to jump from one end of its sway to the other in every frame, which the motion blur drew
	if (frame->currentScene == 0)
#endif /* REND2_RENDMD */
	frame->time = refdef->floatTime;

	tr.sceneUboOffset = RB_AppendConstantsData(
		frame, &sceneBlock, sizeof(sceneBlock));
}

// rend2 look (DH 2026-10-26): r_dlightIntensity / r_dlightRadius scale every dynamic light (sabers, shots, explosions),
// r_baseRoughness = surface roughness for textures without a material map (1 = matte as before)
extern cvar_t* r_dlightIntensity;

static void RB_UpdateLightsConstants(gpuFrame_t* frame, const trRefdef_t* refdef)
{
	LightsBlock lightsBlock = {};

	memcpy(lightsBlock.shadowVP1, refdef->sunShadowMvp[0], sizeof(matrix_t));
	memcpy(lightsBlock.shadowVP2, refdef->sunShadowMvp[1], sizeof(matrix_t));
	memcpy(lightsBlock.shadowVP3, refdef->sunShadowMvp[2], sizeof(matrix_t));

	lightsBlock.numLights = MIN(refdef->num_dlights, MAX_DLIGHTS);
#ifdef REND2_RENDMD
	R_AAA_Rend2Tone(&lightsBlock.rend2Exposure, &lightsBlock.rend2White);
#endif /* REND2_RENDMD */
	// menu model views (RDF_NOWORLDMODEL) keep the menu's own light strength (DH 2026-10-27)
#ifndef REND2_RENDMD
	const float dlightIntensity = (refdef->rdflags & RDF_NOWORLDMODEL) || r_dlightIntensity->value <= 0.0f
		? 1.0f : r_dlightIntensity->value;
#else /* REND2_RENDMD */
	const float dlightIntensity = (refdef->rdflags & RDF_NOWORLDMODEL)
		? 1.0f : (r_dlightIntensity->value <= 0.0f ? 1.0f : r_dlightIntensity->value) * R_AAA_LightScale();
#endif /* REND2_RENDMD */
	for (int i = 0; i < lightsBlock.numLights; ++i)
	{
		const dlight_t* dlight = refdef->dlights + i;
		LightsBlock::Light* lightData = lightsBlock.lights + i;

#ifndef REND2_RENDMD
		VectorSet4(
			lightData->origin,
			dlight->origin[0],
			dlight->origin[1],
			dlight->origin[2],
			dlight->noShadow ? 0.0f : 1.0f);	// w: has a shadow map this frame (r_dlightShadowMax)
#else /* REND2_RENDMD */
		VectorSet4(
			lightData->origin,
			dlight->origin[0],
			dlight->origin[1],
			dlight->origin[2],
			(dlight->noShadow ? 0.0f : 1.0f) + 2.0f * dlight->blade);	// w: has a shadow map this frame (r_dlightShadowMax), RendSJE: + 2 x (1 + saber blade)
#endif /* REND2_RENDMD */
		VectorScale(dlight->color, dlightIntensity, lightData->color);
		lightData->radius = dlight->radius;
	}
	// TODO: Add pshadow data

	tr.lightsUboOffset = RB_AppendConstantsData(
		frame, &lightsBlock, sizeof(lightsBlock));
}

static void RB_UpdateFogsConstants(gpuFrame_t* frame)
{
	FogsBlock fogsBlock = {};
	if (tr.world == nullptr)
	{
		fogsBlock.numFogs = 0;
	}
	else
	{
		fogsBlock.numFogs = tr.world->numfogs - 1; // Don't reserve fog 0 as 'null'
	}

	if (fogsBlock.numFogs > MAX_GPU_FOGS)
	{
		ri.Printf(PRINT_DEVELOPER, "Too many fogs in current map. Increase MAX_GPU_FOGS\n");
		fogsBlock.numFogs = MAX_GPU_FOGS;
	}

	for (int i = 0; i < fogsBlock.numFogs; ++i)
	{
		const fog_t* fog = tr.world->fogs + i + 1;
		FogsBlock::Fog* fogData = fogsBlock.fogs + i;

		VectorCopy4(fog->surface, fogData->plane);
		VectorCopy4(fog->color, fogData->color);
#ifdef REND2_RENDMD
		R_AAA_FogColor(fogData->color);
#endif /* REND2_RENDMD */
		if (r_volumetricFog->integer)
		{
			fogData->depthToOpaque = (-logf(1.5f / 255.0f)) / fog->parms.depthForOpaque * tr.volumetricFogScale * r_volumetricFogScale->value;
		}
		else
		{
			fogData->depthToOpaque = sqrtf(-logf(1.0f / 255.0f)) / fog->parms.depthForOpaque;
		}

		fogData->hasPlane = fog->hasSurface;
	}
	if (tr.refdef.doLAGoggles && fogsBlock.numFogs + 1 <= MAX_GPU_FOGS)
	{
		FogsBlock::Fog* fogData = fogsBlock.fogs + fogsBlock.numFogs;

		vec4_t color = {
			0.75f,
			0.42f + Q_flrand(0.0f, 1.0f) * 0.025f,
			0.07f,
			1.0f
		};
		const float depthForOpaque = (
			r_volumetricFog->integer ?
			(-logf(1.0f / 255.0f)) / 700.f :
			sqrtf(-logf(1.0f / 255.0f)) / 700.f);

		VectorCopy4(color, fogData->color);
#ifdef REND2_RENDMD
		R_AAA_FogColor(fogData->color);
#endif /* REND2_RENDMD */
		fogData->depthToOpaque = depthForOpaque;
		fogData->hasPlane = 0;
		fogsBlock.numFogs++;
	}
	tr.fogsUboOffset = RB_AppendConstantsData(
		frame, &fogsBlock, sizeof(fogsBlock));
}

static void RB_UpdateEntityLightConstants(
	EntityBlock& entityBlock,
	const trRefEntity_t* refEntity)
{
	static const float normalizeFactor = 1.0f / 255.0f;

	VectorScale(refEntity->ambientLight, normalizeFactor, entityBlock.ambientLight);
	VectorScale(refEntity->directedLight, normalizeFactor, entityBlock.directedLight);
	VectorCopy(refEntity->lightDir, entityBlock.lightOrigin);
	for (int f = 0; f < 6; f++)	// r_ambientCube
	{
		VectorScale(refEntity->ambientCube[f], normalizeFactor, entityBlock.ambientCube[f]);
		entityBlock.ambientCube[f][3] = refEntity->ambientCube[0][3];
	}

	vec3_t lightDir;
	float lightRadius = 0.0f;
	VectorCopy(refEntity->modelLightDir, lightDir);
	lightRadius = 300.0f;
	if (r_shadows->integer == 2)
	{
		lightDir[2] = 0.0f;
		VectorNormalize(lightDir);
		VectorSet(lightDir, lightDir[0] * 0.3f, lightDir[1] * 0.3f, 1.0f);
		lightRadius = refEntity->e.lightingOrigin[2] - refEntity->e.shadowPlane + 64.0f;
	}

	VectorCopy(lightDir, entityBlock.modelLightDir);
	entityBlock.lightOrigin[3] = lightRadius;
}

static void RB_UpdateEntityMatrixConstants(
	EntityBlock& entityBlock,
	const trRefEntity_t* refEntity)
{
	orientationr_t ori;
	R_RotateForEntity(refEntity, &backEnd.viewParms, &ori);
	Matrix16Copy(ori.modelMatrix, entityBlock.modelMatrix);
}

static void RB_UpdateEntityModelConstants(
	EntityBlock& entityBlock,
	const trRefEntity_t* refEntity)
{
	static const float normalizeFactor = 1.0f / 255.0f;

	entityBlock.fxVolumetricBase = -1.0f;
	if (refEntity->e.renderfx & RF_VOLUMETRIC)
		entityBlock.fxVolumetricBase = refEntity->e.shaderRGBA[0] * normalizeFactor;

	entityBlock.vertexLerp = 0.0f;
	if (refEntity->e.oldframe || refEntity->e.frame)
		if (refEntity->e.oldframe != refEntity->e.frame)
			entityBlock.vertexLerp = refEntity->e.backlerp;

	entityBlock.entityTime = 0.0f;
	if (refEntity != &tr.worldEntity)
		entityBlock.entityTime = -refEntity->e.shaderTime;
}

// saber slice: the cut planes of a sliced ghoul2 model (world space, the positive side is cut away)
static void RB_UpdateEntitySliceConstants(
	EntityBlock& entityBlock,
	const trRefEntity_t* refEntity)
{
	const refEntity_t& e = refEntity->e;
	entityBlock.sliceCount = 0;
	if (e.reType != RT_MODEL || !e.ghoul2 || !(e.renderfx & RF_SABERSLICE) ||
		e.sliceCount <= 0 || e.sliceCount > MAX_SABER_SLICES)
		return;

	entityBlock.sliceCount = e.sliceCount;
	for (int i = 0; i < MAX_SABER_SLICES; i++)
	{
		if (i < e.sliceCount)
		{
			VectorCopy4(e.slicePlane[i], entityBlock.slicePlanes[i]);
			entityBlock.sliceSign[i] = (e.sliceInvert & (1 << i)) ? -1.0f : 1.0f;
		}
		else
		{
			VectorSet4(entityBlock.slicePlanes[i], 0.0f, 0.0f, 0.0f, -1.0f);
			entityBlock.sliceSign[i] = 1.0f;
		}
	}
	// a metal body (super battle droid) sends heat + 2: the shaders draw hot metal instead of flesh
	bool metal = false;
	for (int i = 0; i < e.sliceCount; i++)
	{
		if (e.sliceBone[i] & SABERSLICE_METAL)
			metal = true;
	}
	entityBlock.sliceHeat = Com_Clamp(0.0f, 1.0f, e.sliceHeat) + (metal ? 2.0f : 0.0f);
}

static void RB_UpdateSkyEntityConstants(gpuFrame_t* frame, const trRefdef_t* refdef)
{
	EntityBlock skyEntityBlock = {};
	skyEntityBlock.fxVolumetricBase = -1.0f;

	if (tr.world && tr.world->skyboxportal)
		Matrix16Translation(tr.skyPortalParms.ori.origin, skyEntityBlock.modelMatrix);
	else
		Matrix16Translation(refdef->vieworg, skyEntityBlock.modelMatrix);
	tr.skyEntityUboOffset = RB_AppendConstantsData(
		frame, &skyEntityBlock, sizeof(skyEntityBlock));
}

static void ComputeDeformValues(
	//const trRefEntity_t *refEntity,
	const shader_t* shader,
	deform_t* type,
	genFunc_t* waveFunc,
	vec4_t deformParams0,
	vec4_t deformParams1)
{
	// u_DeformGen
	*type = DEFORM_NONE;
	*waveFunc = GF_NONE;

	// Handled via the CGEN_DISINTEGRATION_2 color gen, as both just happen at the same time
	/*if (refEntity->e.renderfx & RF_DISINTEGRATE2)
	{
		*type = DEFORM_DISINTEGRATION;
		return;
	}*/

	if (!ShaderRequiresCPUDeforms(shader))
	{
		// only support the first one
		const deformStage_t* ds = &shader->deforms[0];

		switch (ds->deformation)
		{
		case DEFORM_WAVE:
			*type = DEFORM_WAVE;
			*waveFunc = ds->deformationWave.func;

			deformParams0[0] = ds->deformationWave.base;
			deformParams0[1] = ds->deformationWave.amplitude;
			deformParams0[2] = ds->deformationWave.phase;
			deformParams0[3] = ds->deformationWave.frequency;
			deformParams1[0] = ds->deformationSpread;
			deformParams1[1] = 0.0f;
			deformParams1[2] = 0.0f;
			break;

		case DEFORM_BULGE:
			*type = DEFORM_BULGE;

			deformParams0[0] = 0.0f;
			deformParams0[1] = ds->bulgeHeight; // amplitude
			deformParams0[2] = ds->bulgeWidth;  // phase
			deformParams0[3] = ds->bulgeSpeed * 0.1f;  // frequency
			deformParams1[0] = 0.0f;
			deformParams1[1] = 0.0f;
			deformParams1[2] = 0.0f;

			if (ds->bulgeSpeed == 0.0f && ds->bulgeWidth == 0.0f)
				*type = DEFORM_BULGE_UNIFORM;

			break;

		case DEFORM_MOVE:
			*type = DEFORM_MOVE;
			*waveFunc = ds->deformationWave.func;

			deformParams0[0] = ds->deformationWave.base;
			deformParams0[1] = ds->deformationWave.amplitude;
			deformParams0[2] = ds->deformationWave.phase;
			deformParams0[3] = ds->deformationWave.frequency;
			deformParams1[0] = ds->moveVector[0];
			deformParams1[1] = ds->moveVector[1];
			deformParams1[2] = ds->moveVector[2];

			break;

		case DEFORM_NORMALS:
			*type = DEFORM_NORMALS;

			deformParams0[0] = 0.0f;
			deformParams0[1] = ds->deformationWave.amplitude; // amplitude
			deformParams0[2] = 0.0f;  // phase
			deformParams0[3] = ds->deformationWave.frequency;  // frequency
			deformParams1[0] = 0.0f;
			deformParams1[1] = 0.0f;
			deformParams1[2] = 0.0f;
			break;

		case DEFORM_PROJECTION_SHADOW:
			*type = DEFORM_PROJECTION_SHADOW;
			/*
			deformParams0[0] = backEnd.ori.axis[0][2];
			deformParams0[1] = backEnd.ori.axis[1][2];
			deformParams0[2] = backEnd.ori.axis[2][2];
			deformParams0[3] = backEnd.ori.origin[2] - refEntity->e.shadowPlane;

			vec3_t lightDir;
			VectorCopy(refEntity->modelLightDir, lightDir);
			lightDir[2] = 0.0f;
			VectorNormalize(lightDir);
			VectorSet(lightDir, lightDir[0] * 0.3f, lightDir[1] * 0.3f, 1.0f);

			deformParams1[0] = lightDir[0];
			deformParams1[1] = lightDir[1];
			deformParams1[2] = lightDir[2];*/
			break;

		default:
			break;
		}
	}
}

void RB_AddShaderToShaderInstanceUBO(shader_t* shader)
{
	if (shader->numDeforms != 1 && !shader->portalRange && !shader->timeOffset && !shader->grassCutPlant)
	{
		shader->ShaderInstanceUboOffset = -1;
		return;
	}

	ShaderInstanceBlock shaderInstanceBlock = {};
	ComputeDeformValues(
		shader,
		(deform_t*)&shaderInstanceBlock.deformType,
		(genFunc_t*)&shaderInstanceBlock.deformFunc,
		shaderInstanceBlock.deformParams0,
		shaderInstanceBlock.deformParams1);
	shaderInstanceBlock.portalRange = shader->portalRange;
	shaderInstanceBlock.time = -shader->timeOffset;

	shader->ShaderInstanceUboOffset = RB_AddShaderInstanceBlock((void*)&shaderInstanceBlock);
}

static void RB_UpdateEntityConstants(
	gpuFrame_t* frame, const trRefdef_t* refdef)
{
	memset(tr.entityUboOffsets, 0, sizeof(tr.entityUboOffsets));
	memset(tr.previousEntityUboOffsets, 0, sizeof(tr.previousEntityUboOffsets));

	// saber slice: forget this scene buffer's sliced entities from the last time it was filled
	const GLuint sceneUbo = frame->ubo[frame->currentScene];
	RB_SliceForgetEntityUbos(sceneUbo);

	trRefEntity_t* ent = &tr.worldEntity;
	R_SetupEntityLighting(refdef, ent);

	EntityBlock worldEntityBlock = {};
	RB_UpdateEntityLightConstants(worldEntityBlock, ent);
	RB_UpdateEntityMatrixConstants(worldEntityBlock, ent);
	RB_UpdateEntityModelConstants(worldEntityBlock, ent);

	tr.entityUboOffsets[REFENTITYNUM_WORLD] = RB_AppendConstantsData(
		frame, &worldEntityBlock, sizeof(worldEntityBlock));

	for (int i = 0; i < refdef->num_entities; i++)
	{
		ent = &refdef->entities[i];

		if (ent->e.reType != RT_MODEL
			&& ent->e.shaderTime == -worldEntityBlock.entityTime
			&& !(ent->e.renderfx & RF_VOLUMETRIC))
		{
			tr.entityUboOffsets[i] = tr.entityUboOffsets[REFENTITYNUM_WORLD];
			tr.previousEntityUboOffsets[i] = -1;
			continue;
		}

		R_SetupEntityLighting(refdef, ent);

		EntityBlock entityBlock = {};
		RB_UpdateEntityLightConstants(entityBlock, ent);
		RB_UpdateEntityMatrixConstants(entityBlock, ent);
		RB_UpdateEntityModelConstants(entityBlock, ent);
		RB_UpdateEntitySliceConstants(entityBlock, ent);

		if (entityBlock == worldEntityBlock)
			tr.entityUboOffsets[i] = tr.entityUboOffsets[REFENTITYNUM_WORLD];
		else
			tr.entityUboOffsets[i] = RB_AppendConstantsData(
				frame, &entityBlock, sizeof(entityBlock));
		if (entityBlock.sliceCount > 0)
			RB_SliceRegisterEntityUbo(sceneUbo, (size_t)tr.entityUboOffsets[i], entityBlock.sliceCount);
		tr.previousEntityUboOffsets[i] = -1;

		if (!backEndData->cachePreviousFrameUbos)
			continue;

		// We only want to track models as these might have different model matrices across frames
		if (ent->e.reType != RT_MODEL)
			continue;

		model_t* model = R_GetModelByHandle(ent->e.hModel);
		if (!model)
			continue;

		if (frame->numCachedModelUboOffsets >= MAX_REFENTITIES)
		{
			ri.Printf(PRINT_DEVELOPER, "Too many models to cache, skipping now.\n");
		}
		else
		{
			frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].type = model->type;
			frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].hModel = ent->e.hModel;
			if ((model->type == MOD_MDXM || model->type == MOD_BAD) && ent->e.ghoul2)
				frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].ghoulPointer = ent->e.ghoul2;
			else
				frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].ghoulPointer = nullptr;

			VectorCopy(ent->e.origin, frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].origin);
			VectorClear(frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].velocity);
			frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets].modelUboOffset = tr.entityUboOffsets[i];
			frame->numCachedModelUboOffsets++;
		}

		if (!backEndData->previousFrame)
			continue;

		float shortestDistance = 9999999.0f;
		int foundCache = -1;
		for (int j = 0; j < backEndData->previousFrame->numCachedModelUboOffsets; j++)
		{
			modelUboCache_t* currentCache = &backEndData->previousFrame->cachedModelUboOffsets[j];
			if (currentCache->type != model->type)
				continue;

			// ghoul2 models have a unique pointer, so no need to guess later
			if ((model->type == MOD_MDXM || model->type == MOD_BAD) && currentCache->ghoulPointer == ent->e.ghoul2)
			{
				shortestDistance = 0;
				foundCache = j;
				break;
			}
			if (currentCache->hModel != ent->e.hModel)
				continue;

			// shortest path, model hasn't moved between frames
			if (VectorCompare(currentCache->origin, ent->e.origin))
			{
				foundCache = j;
				shortestDistance = 0.f;
				break;
			}

			// use the predicted position for matching models
			vec3_t predictedOrigin;
			VectorAdd(currentCache->origin, currentCache->velocity, predictedOrigin);
			float sqrDist = DistanceSquared(predictedOrigin, ent->e.origin);
			if (sqrDist < shortestDistance)
			{
				foundCache = j;
				shortestDistance = sqrDist;
			}
		}

		if (foundCache == -1)
			continue;

		if (frame->numCachedModelUboOffsets <= MAX_REFENTITIES)
			VectorSubtract(
				ent->e.origin,
				backEndData->previousFrame->cachedModelUboOffsets[foundCache].origin,
				frame->cachedModelUboOffsets[frame->numCachedModelUboOffsets - 1].velocity);

		tr.previousEntityUboOffsets[i] = backEndData->previousFrame->cachedModelUboOffsets[foundCache].modelUboOffset;
	}

	RB_UpdateSkyEntityConstants(frame, refdef);
}

static void RB_UpdateGhoul2Constants(gpuFrame_t* frame, const trRefdef_t* refdef)
{
	for (int i = 0; i < refdef->num_entities; i++)
	{
		const trRefEntity_t* ent = &refdef->entities[i];
		if (ent->e.reType != RT_MODEL)
			continue;

		model_t* model = R_GetModelByHandle(ent->e.hModel);
		if (!model)
			continue;

		switch (model->type)
		{
		case MOD_MDXM:
		case MOD_BAD:
		{
			// Transform Bones and upload them
			RB_TransformBones(ent, refdef, backEndData->realFrameNumber, frame);
		}
		break;

		default:
			break;
		}
	}
}

void RB_UpdateConstants(const trRefdef_t* refdef)
{
	PROFILE_ZONE("R: constants (camera, lights, bones, entities)");
	gpuFrame_t* frame = backEndData->currentFrame;
	RB_BeginConstantsUpdate(frame);

	RB_UpdateCameraConstants(frame);
	RB_UpdateSceneConstants(frame, refdef);
	RB_UpdateTemporalConstants(frame, backEndData->previousFrame);
	RB_UpdateLightsConstants(frame, refdef);
	RB_UpdateFogsConstants(frame);
	RB_UpdateGhoul2Constants(frame, refdef);
	R_HolsteredGuns(const_cast<trRefdef_t*>(refdef));	// 2026-12-22 the bones of all are posed now, the models not yet placed
	RB_UpdateEntityConstants(frame, refdef);

	RB_EndConstantsUpdate(frame);
}

/*
=============
RB_DrawBuffer

=============
*/
static const void* RB_DrawBuffer(const void* data) {
	const drawBufferCommand_t* cmd = nullptr;

	cmd = (const drawBufferCommand_t*)data;

	// finish any 2D drawing if needed
	if (tess.numIndexes)
		RB_EndSurface();

	return (const void*)(cmd + 1);
}

/*
===============
RB_ShowImages

Draw all the images to the screen, on top of whatever
was there.  This is used to test for texture thrashing.

Also called by RE_EndRegistration
===============
*/
void RB_ShowImages(void) {
	int		i = 0;
	image_t* image = nullptr;
	float	x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
	int		start = 0, end = 0;

	RB_SetGL2D();

	qglClear(GL_COLOR_BUFFER_BIT);

	qglFinish();

	start = ri.Milliseconds();

	image = tr.images;
	for (i = 0; i < tr.numImages; i++, image = image->poolNext) {
		w = glConfig.vidWidth / static_cast<float>(20);
		h = glConfig.vidHeight / static_cast<float>(15);
		x = i % 20 * w;
		y = i / static_cast<float>(20) * h;

		// show in proportional size in mode 2
		if (r_showImages->integer == 2) {
			w *= image->uploadWidth / 512.0f;
			h *= image->uploadHeight / 512.0f;
		}

		{
			vec4_t quadVerts[4]; // all set below; no {} (it made /analyze report a NULL dereference, C6011)

			GL_Bind(image);

			VectorSet4(quadVerts[0], x, y, 0, 1);
			VectorSet4(quadVerts[1], x + w, y, 0, 1);
			VectorSet4(quadVerts[2], x + w, y + h, 0, 1);
			VectorSet4(quadVerts[3], x, y + h, 0, 1);

			RB_InstantQuad(quadVerts);
		}
	}

	qglFinish();

	end = ri.Milliseconds();
	ri.Printf(PRINT_ALL, "%i msec to draw all images\n", end - start);
}

/*
=============
RB_ColorMask

=============
*/
static const void* RB_ColorMask(const void* data)
{
	const colorMaskCommand_t* cmd = (colorMaskCommand_t*)data;

	// finish any 2D drawing if needed
	RB_EndSurface();

	// reverse color mask, so 0 0 0 0 is the default
	backEnd.colorMask[0] = (qboolean)(!cmd->rgba[0]);
	backEnd.colorMask[1] = (qboolean)(!cmd->rgba[1]);
	backEnd.colorMask[2] = (qboolean)(!cmd->rgba[2]);
	backEnd.colorMask[3] = (qboolean)(!cmd->rgba[3]);

	qglColorMask(cmd->rgba[0], cmd->rgba[1], cmd->rgba[2], cmd->rgba[3]);

	return (const void*)(cmd + 1);
}

/*
=============
RB_ClearDepth

=============
*/
static const void* RB_ClearDepth(const void* data)
{
	const clearDepthCommand_t* cmd = (clearDepthCommand_t*)data;

	// finish any 2D drawing if needed
	if (tess.numIndexes)
		RB_EndSurface();

	// texture swapping test
	if (r_showImages->integer)
		RB_ShowImages();

	if (!tr.renderFbo || backEnd.framePostProcessed)
	{
		FBO_Bind(NULL);
	}
	else
	{
		FBO_Bind(tr.renderFbo);
	}

	qglClear(GL_DEPTH_BUFFER_BIT);

	// if we're doing MSAA, clear the depth texture for the resolve buffer
	if (tr.msaaResolveFbo)
	{
		FBO_Bind(tr.msaaResolveFbo);
		qglClear(GL_DEPTH_BUFFER_BIT);
	}

	return (const void*)(cmd + 1);
}

/*
=============
RB_SwapBuffers

=============
*/
static const void* RB_SwapBuffers(const void* data) {
	PROFILE_ZONE("Swap buffers command");
	const swapBuffersCommand_t* cmd = nullptr;

	// finish any 2D drawing if needed
	if (tess.numIndexes) {
		RB_EndSurface();
	}

	ResetGhoul2RenderableSurfaceHeap();

	// texture swapping test
	if (r_showImages->integer) {
		RB_ShowImages();
	}

	cmd = (const swapBuffersCommand_t*)data;

	// we measure overdraw by reading back the stencil buffer and
	// counting up the number of increments that have happened
	if (r_measureOverdraw->integer) {
		int i = 0;
		long sum = 0;
		unsigned char* stencilReadback = nullptr;

		stencilReadback = (unsigned char*)Hunk_AllocateTempMemory(glConfig.vidWidth * glConfig.vidHeight);
		qglReadPixels(0, 0, glConfig.vidWidth, glConfig.vidHeight, GL_STENCIL_INDEX, GL_UNSIGNED_BYTE, stencilReadback);

		for (i = 0; i < glConfig.vidWidth * glConfig.vidHeight; i++) {
			sum += stencilReadback[i];
		}

		backEnd.pc.c_overDraw += sum;
		Hunk_FreeTempMemory(stencilReadback);
	}

	if (!backEnd.framePostProcessed)
	{
		if (tr.msaaResolveFbo && r_hdr->integer)
		{
			// Resolving an RGB16F MSAA FBO to the screen messes with the brightness, so resolve to an RGB16F FBO first
			FBO_FastBlit(tr.renderFbo, NULL, tr.msaaResolveFbo, NULL, GL_COLOR_BUFFER_BIT, GL_NEAREST);
			FBO_FastBlit(tr.msaaResolveFbo, NULL, NULL, NULL, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		}
		else if (tr.renderFbo)
		{
			FBO_FastBlit(tr.renderFbo, NULL, NULL, NULL, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		}
	}

	// r_reshadeDepth (KatarnEngine): ReShade and other OpenGL post-process injectors only see the window's own
	// depth buffer; rend2 draws the world into its own framebuffer, so give them a copy of its depth
	if (r_reshadeDepth->integer && tr.renderFbo && tr.renderFbo->frameBuffer)
	{
		qglBindFramebuffer(GL_READ_FRAMEBUFFER, tr.renderFbo->frameBuffer);
		qglBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
		qglBlitFramebuffer(0, 0, tr.renderFbo->width, tr.renderFbo->height, 0, 0, glConfig.vidWidth, glConfig.vidHeight,
			GL_DEPTH_BUFFER_BIT, GL_NEAREST);
		while (qglGetError() != GL_NO_ERROR) {}	// formats or sizes can differ: then ReShade just has no depth
		qglBindFramebuffer(GL_FRAMEBUFFER, 0);
		glState.currentFBO = nullptr;
	}

	if (tr.renderFbo)
	{
		// MovieDuels (DH 2026-10-27): start every frame with a black render FBO. Frames without a 3D scene (menus,
		// videos) draw straight into it and nothing ever cleared it. With r_hdr its float buffer kept the values above 1
		// that overbright 2D and additive menu layers leave; they grew frame after frame up to Inf/NaN, which no blended
		// draw can paint over, so the MP menus and videos posterised (logo black/white).
		FBO_t* oldFbo = glState.currentFBO;
		FBO_Bind(tr.renderFbo);
		qglColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
		qglScissor(0, 0, tr.renderFbo->width, tr.renderFbo->height);
		qglClearBufferfv(GL_COLOR, 0, colorBlack);
		qglClearBufferfv(GL_COLOR, 1, colorBlack);
		qglScissor(glState.viewportOrigin[0], glState.viewportOrigin[1], glState.viewportSize[0], glState.viewportSize[1]);
		qglColorMask(!backEnd.colorMask[0], !backEnd.colorMask[1], !backEnd.colorMask[2], !backEnd.colorMask[3]);
		FBO_Bind(oldFbo);
	}

	if (tr.numFramesToCapture > 0)
	{
		tr.numFramesToCapture--;
		if (!tr.numFramesToCapture)
		{
			ri.Printf(PRINT_ALL, "Frames captured\n");
			ri.FS_FCloseFile(tr.debugFile);
			tr.debugFile = 0;
		}
	}

	R_NewFrameSync();

	GLimp_LogComment("***************** RB_SwapBuffers *****************\n\n\n");

	R_PushDebugGroup(AL_NONE, "Done with frame");

	ri.WIN_Present(&window);

	return (const void*)(cmd + 1);
}

#ifdef REND2_RENDMD
void RB_GlowChain(image_t* picture)
{
	GL_Cull(CT_TWO_SIDED);
	RB_BloomDownscale(tr.glowImage, tr.glowFboScaled[0]);

	if (r_dynamicGlowBloom->value > 0.0f)
	{
		FBO_Bind(tr.glowFboScaled[0]);
		GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
		GL_SetViewportAndScissor(0, 0, tr.renderFbo->width, tr.renderFbo->height);

		GLSL_BindProgram(&tr.highpassShader);
		GL_BindToTMU(picture, 0);
		GLSL_SetUniformVec3(&tr.highpassShader, UNIFORM_TONEMINAVGMAXLINEAR, tr.refdef.toneMinAvgMaxLinear);
		GLSL_SetUniformFloat(&tr.highpassShader, UNIFORM_BLOOMSTRENGTH, r_dynamicGlowBloom->value);

		// Draw fullscreen triangle
		qglDrawArrays(GL_TRIANGLES, 0, 3);
	}

	int numPasses = Com_Clampi(1, ARRAY_LEN(tr.glowFboScaled), r_dynamicGlowPasses->integer);
	for (int i = 1; i < numPasses; i++)
		RB_BloomDownscale(tr.glowFboScaled[i - 1], tr.glowFboScaled[i]);

	for (int i = numPasses - 2; i >= 0; i--)
		RB_BloomUpscale(tr.glowFboScaled[i + 1], tr.glowFboScaled[i]);
}

#endif /* REND2_RENDMD */
/*
=============
RB_PostProcess

=============
*/
static const void* RB_PostProcess(const void* data)
{
	PROFILE_ZONE("Post process");
	const postProcessCommand_t* cmd = (const postProcessCommand_t*)data;
	FBO_t* srcFbo = nullptr;
	vec4i_t srcBox{}, dstBox{};
	qboolean autoExposure;

	// finish any 2D drawing if needed
	if (tess.numIndexes)
		RB_EndSurface();

	if (cmd)
	{
		backEnd.refdef = cmd->refdef;
		backEnd.viewParms = cmd->viewParms;
	}

	srcFbo = tr.renderFbo;
	if (tr.msaaResolveFbo)
	{
		// Resolve the MSAA before anything else
		// Can't resolve just part of the MSAA FBO, so multiple views will suffer a performance hit here
		FBO_FastBlit(tr.renderFbo, NULL, tr.msaaResolveFbo, NULL, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
		srcFbo = tr.msaaResolveFbo;

		if (r_ssr->integer > 0 && tr.ssrMaskImage)
		{
			FBO_FastBlitIndexed(tr.renderFbo, tr.msaaResolveFbo, 2, 2, GL_COLOR_BUFFER_BIT, GL_NEAREST); // r_ssr material mask (Jace 2026-11-04)
		}

#ifdef REND2_RENDMD
		if (R_AAA_BladeLayer())
			FBO_FastBlitIndexed(tr.renderFbo, tr.msaaResolveFbo, 3, 3, GL_COLOR_BUFFER_BIT, GL_NEAREST);

#endif /* REND2_RENDMD */
		if (r_dynamicGlow->integer)
		{
			FBO_FastBlitIndexed(tr.renderFbo, tr.msaaResolveFbo, 1, 1, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		}
	}

	dstBox[0] = backEnd.viewParms.viewportX;
	dstBox[1] = backEnd.viewParms.viewportY;
	dstBox[2] = backEnd.viewParms.viewportWidth;
	dstBox[3] = backEnd.viewParms.viewportHeight;

#if 0
	if (R_SsaoActive())
	{
		srcBox[0] = backEnd.viewParms.viewportX * tr.screenSsaoImage->width / (float)glConfig.vidWidth;
		srcBox[1] = backEnd.viewParms.viewportY * tr.screenSsaoImage->height / (float)glConfig.vidHeight;
		srcBox[2] = backEnd.viewParms.viewportWidth * tr.screenSsaoImage->width / (float)glConfig.vidWidth;
		srcBox[3] = backEnd.viewParms.viewportHeight * tr.screenSsaoImage->height / (float)glConfig.vidHeight;

		//FBO_BlitFromTexture(tr.screenSsaoImage, srcBox, NULL, srcFbo, dstBox, NULL, NULL, GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO);
		srcBox[1] = tr.screenSsaoImage->height - srcBox[1];
		srcBox[3] = -srcBox[3];

		int blendMode = GLS_SRCBLEND_DST_COLOR | GLS_DSTBLEND_ZERO;
		if (R_SsaoActive() == 2)
			blendMode = GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO;

		FBO_Blit(tr.screenSsaoFbo, srcBox, NULL, srcFbo, dstBox, NULL, NULL, blendMode);
	}
#endif

#ifndef REND2_RENDMD
	if (r_dynamicGlow->integer)
#else /* REND2_RENDMD */
	// the cinematic path (r_aaa) does its own anti-aliasing, bloom and tone map
	const bool aaa = RB_AAA_PostProcess(srcFbo, dstBox);

	if (r_dynamicGlow->integer && !aaa)
#endif /* REND2_RENDMD */
	{
#ifndef REND2_RENDMD
		GL_Cull(CT_TWO_SIDED);
		RB_BloomDownscale(tr.glowImage, tr.glowFboScaled[0]);

		if (r_dynamicGlowBloom->value > 0.0f)
		{
			FBO_Bind(tr.glowFboScaled[0]);
			GL_State(GLS_DEPTHTEST_DISABLE | GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE);
			GL_SetViewportAndScissor(0, 0, tr.renderFbo->width, tr.renderFbo->height);

			GLSL_BindProgram(&tr.highpassShader);
			GL_BindToTMU(tr.renderImage, 0);
			GLSL_SetUniformVec3(&tr.highpassShader, UNIFORM_TONEMINAVGMAXLINEAR, tr.refdef.toneMinAvgMaxLinear);
			GLSL_SetUniformFloat(&tr.highpassShader, UNIFORM_BLOOMSTRENGTH, r_dynamicGlowBloom->value);

			// Draw fullscreen triangle
			qglDrawArrays(GL_TRIANGLES, 0, 3);
		}

		int numPasses = Com_Clampi(1, ARRAY_LEN(tr.glowFboScaled), r_dynamicGlowPasses->integer);
		for (int i = 1; i < numPasses; i++)
			RB_BloomDownscale(tr.glowFboScaled[i - 1], tr.glowFboScaled[i]);

		for (int i = numPasses - 2; i >= 0; i--)
			RB_BloomUpscale(tr.glowFboScaled[i + 1], tr.glowFboScaled[i]);
#else /* REND2_RENDMD */
		RB_GlowChain(tr.renderImage);
#endif /* REND2_RENDMD */
	}
	srcBox[0] = backEnd.viewParms.viewportX;
	srcBox[1] = backEnd.viewParms.viewportY;
	srcBox[2] = backEnd.viewParms.viewportWidth;
	srcBox[3] = backEnd.viewParms.viewportHeight;

#ifndef REND2_RENDMD
	if (r_smaa->integer)
#else /* REND2_RENDMD */
	if (r_smaa->integer && !aaa)
#endif /* REND2_RENDMD */
	{
		GL_Cull(CT_TWO_SIDED);
		GL_State(GLS_DEPTHTEST_DISABLE);

		FBO_Bind(tr.smaaEdgeFbo);
		GL_SetViewportAndScissor(0, 0, tr.smaaEdgeFbo->width, tr.smaaEdgeFbo->height);
		qglClearBufferfv(GL_COLOR, 0, colorBlack);
		GLSL_BindProgram(&tr.smaaEdgeShader);
		GL_BindToTMU(tr.renderImage, 0);
		qglDrawArrays(GL_TRIANGLES, 0, 3);

		FBO_Bind(tr.smaaBlendFbo);
		GL_SetViewportAndScissor(0, 0, tr.smaaBlendFbo->width, tr.smaaBlendFbo->height);
		qglClearBufferfv(GL_COLOR, 0, colorBlack);
		GLSL_BindProgram(&tr.smaaBlendShader);
		vec4_t subsamplesIndices{};
		if (r_smaa->integer == 1 || r_smaa->integer == 3)
			VectorSet4(subsamplesIndices, 0.f, 0.f, 0.f, 0.f);
		else if (r_smaa->integer == 2)
		{
			if (backEndData->realFrameNumber % 2 == 0)
				VectorSet4(subsamplesIndices, 1.f, 1.f, 1.f, 0.f);
			else
				VectorSet4(subsamplesIndices, 2.f, 2.f, 2.f, 0.f);
		}
		GLSL_SetUniformVec4(&tr.smaaBlendShader, UNIFORM_VIEWINFO, subsamplesIndices);
		GL_BindToTMU(tr.smaaEdgeImage, 0);
		GL_BindToTMU(tr.smaaAreaImage, 1);
		GL_BindToTMU(tr.smaaSearchImage, 2);
		qglDrawArrays(GL_TRIANGLES, 0, 3);

		if (r_smaa->integer == 2)
		{
			FBO_Bind(tr.smaaResolveFbo);
			GL_SetViewportAndScissor(0, 0, tr.smaaResolveFbo->width, tr.smaaResolveFbo->height);
			GLSL_BindProgram(&tr.smaaResolveShader);
			GL_BindToTMU(tr.renderImage, 0);
			GL_BindToTMU(tr.smaaBlendImage, 1);
			GL_BindToTMU(tr.velocityImage, 2);
			GLSL_SetUniformVec4(&tr.smaaResolveShader, UNIFORM_COLOR, colorWhite);
			qglDrawArrays(GL_TRIANGLES, 0, 3);

			FBO_Bind(srcFbo);
			GL_SetViewportAndScissor(0, 0, srcFbo->width, srcFbo->height);
			GLSL_BindProgram(&tr.smaaTemporalResolveShader);
			GL_BindToTMU(tr.smaaResolveImage, 0);
			GL_BindToTMU(tr.historyImage, 1);
			GL_BindToTMU(tr.velocityImage, 2);
			GLSL_SetUniformVec4(&tr.smaaResolveShader, UNIFORM_COLOR, colorWhite);
			qglDrawArrays(GL_TRIANGLES, 0, 3);

			FBO_FastBlitFromTexture(tr.renderImage, tr.historyFbo, dstBox, NULL, 0);
		}
	}

	float exposure = r_cameraExposure->value + tr.overbright;

	if (srcFbo)
	{
#ifndef REND2_RENDMD
		if (r_hdr->integer && (r_toneMap->integer || r_forceToneMap->integer))
#else /* REND2_RENDMD */
		if (aaa)
		{
		}
		else if (r_hdr->integer && (r_toneMap->integer || r_forceToneMap->integer))
#endif /* REND2_RENDMD */
		{
			autoExposure = (qboolean)(r_autoExposure->integer || r_forceAutoExposure->integer);
			RB_ToneMap(srcFbo, srcBox, NULL, dstBox, autoExposure);
		}
		else if (r_smaa->integer == 1)
		{
			FBO_Bind(NULL);
			GL_SetViewportAndScissor(0, 0, srcFbo->width, srcFbo->height);
			GLSL_BindProgram(&tr.smaaResolveShader);
			GL_BindToTMU(tr.renderImage, 0);
			GL_BindToTMU(tr.smaaBlendImage, 1);
			GL_BindToTMU(tr.velocityImage, 2);
			if (exposure == 0.0f)
			{
				GLSL_SetUniformVec4(&tr.smaaResolveShader, UNIFORM_COLOR, colorWhite);
			}
			else
			{
				vec4_t color{};
				color[0] =
					color[1] =
					color[2] = pow(2, exposure);
				color[3] = 1.0f;
				GLSL_SetUniformVec4(&tr.smaaResolveShader, UNIFORM_COLOR, color);
			}
			qglDrawArrays(GL_TRIANGLES, 0, 3);
		}
		else if (exposure == 0.0f)
		{
			FBO_FastBlit(srcFbo, srcBox, NULL, dstBox, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		}
		else
		{
			vec4_t color{};

			color[0] =
				color[1] =
				color[2] = pow(2, exposure);
			color[3] = 1.0f;

			FBO_FastBlitFromTexture(srcFbo->colorImage[0], NULL, dstBox, color, 0);
		}

		// Copy depth buffer to the backbuffer for depth culling refractive surfaces
		FBO_FastBlit(srcFbo, srcBox, NULL, dstBox, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
	}

	if (r_drawSunRays->integer)
		RB_SunRays(NULL, srcBox, NULL, dstBox);

#if 0
	if (backEnd.refdef.blurFactor > 0.0f)
		RB_BokehBlur(NULL, srcBox, NULL, dstBox, backEnd.refdef.blurFactor);
#endif

	if (r_debugWeather->integer == 2)
	{
		FBO_BlitFromTexture(tr.weatherDepthImage, NULL, NULL, NULL, nullptr, NULL, NULL, 0);
	}

	if (R_SsaoActive() == 2)
	{
		vec4i_t dstBox{};
		VectorSet4(dstBox, 0, glConfig.vidHeight, 512, -512);
		FBO_BlitFromTexture(tr.screenSsaoImage, NULL, NULL, NULL, dstBox, NULL, NULL, 0);
		VectorSet4(dstBox, 512, glConfig.vidHeight, 512, -512);
		FBO_BlitFromTexture(tr.quarterImage[0], NULL, NULL, NULL, dstBox, NULL, NULL, 0);
		VectorSet4(dstBox, 1024, glConfig.vidHeight, 512, -512);
		FBO_BlitFromTexture(tr.quarterImage[1], NULL, NULL, NULL, dstBox, NULL, NULL, 0);
	}

	if (0)
	{
		vec4i_t dstBox{};
		VectorSet4(dstBox, 256, glConfig.vidHeight - 256, 256, 256);
		FBO_BlitFromTexture(tr.sunRaysImage, NULL, NULL, NULL, dstBox, NULL, NULL, 0);
	}

#if 0
	if (r_cubeMapping->integer && tr.numCubemaps)
	{
		vec4i_t dstBox;
		int cubemapIndex = R_CubemapForPoint(backEnd.viewParms.ori.origin);

		if (cubemapIndex)
		{
			VectorSet4(dstBox, 0, glConfig.vidHeight - 256, 256, 256);
			//FBO_BlitFromTexture(tr.renderCubeImage, NULL, NULL, NULL, dstBox, &tr.testcubeShader, NULL, 0);
			FBO_BlitFromTexture(tr.cubemaps[cubemapIndex - 1], NULL, NULL, NULL, dstBox, &tr.testcubeShader, NULL, 0);
		}
	}
#endif

#ifndef REND2_RENDMD
	if (r_dynamicGlow->integer != 0)
#else /* REND2_RENDMD */
	if (r_dynamicGlow->integer != 0 && !aaa)
#endif /* REND2_RENDMD */
	{
		// Composite the glow/bloom texture
		int blendFunc = 0;
		vec4_t color{};
		color[0] =
			color[1] =
			color[2] = pow(2, exposure);
		color[3] = 1.0f;

		if (r_dynamicGlow->integer == 2)
		{
			// Debug output
			blendFunc = GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO;
		}
		else if (r_dynamicGlowSoft->integer)
		{
			blendFunc = GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE_MINUS_SRC_COLOR;
			color[0] = color[1] = color[2] = r_dynamicGlowIntensity->value;
		}
		else
		{
			blendFunc = GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE;
			color[0] = color[1] = color[2] = r_dynamicGlowIntensity->value;
		}

		FBO_FastBlitFromTexture(tr.glowFboScaled[0]->colorImage[0], NULL, dstBox, color, blendFunc);
	}

	// r_ssr: screen space reflections (ReShade style, colour + depth only) of the finished
	// 3D view, after tone map, SMAA and glow so saber glow shows up in the reflections.
	// The view is copied into the r_sharpen image (free until the sharpen pass below).
#ifndef REND2_RENDMD
	if (r_ssr->integer > 0 && tr.sharpenFbo && tr.ssrShader.program && tr.renderFbo && tr.renderDepthImage
#else /* REND2_RENDMD */
	if (!aaa && r_ssr->integer > 0 && tr.sharpenFbo && tr.ssrShader.program && tr.renderFbo && tr.renderDepthImage
#endif /* REND2_RENDMD */
		&& !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && !(backEnd.viewParms.flags & VPF_DEPTHSHADOW))
	{
		const float* proj = backEnd.viewParms.projectionMatrix;
		vec4_t ssrProjection, ssrParams, ssrViewport, ssrUp;
		VectorSet4(ssrProjection, proj[0], proj[5], proj[8], proj[9]);
		VectorSet4(ssrParams, proj[10], proj[14],
			Com_Clamp(0.0f, 1.0f, r_ssrStrength->value), Com_Clamp(64.0f, 8192.0f, r_ssrMaxDistance->value));
		VectorSet4(ssrViewport, (float)dstBox[0], (float)dstBox[1], (float)dstBox[2], (float)dstBox[3]);
		// world up (0 0 1) in view space: x = right (-left), y = up, z = forward
		VectorSet4(ssrUp,
			-backEnd.viewParms.ori.axis[1][2],
			backEnd.viewParms.ori.axis[2][2],
			backEnd.viewParms.ori.axis[0][2],
			(float)Com_Clampi(1, 2, r_ssr->integer));

		FBO_FastBlit(NULL, dstBox, tr.sharpenFbo, dstBox, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		FBO_Bind(NULL);
		GL_SetViewportAndScissor(dstBox[0], dstBox[1], dstBox[2], dstBox[3]);
		GL_Cull(CT_TWO_SIDED);
		GL_State(GLS_DEPTHTEST_DISABLE);
		GLSL_BindProgram(&tr.ssrShader);
		GL_BindToTMU(tr.sharpenImage, TB_COLORMAP);
		GL_BindToTMU(tr.renderDepthImage, TB_LIGHTMAP);
		if (tr.ssrMaskImage) GL_BindToTMU(tr.ssrMaskImage, TB_NORMALMAP); // r_ssr material mask (Jace 2026-11-04)
		GLSL_SetUniformVec4(&tr.ssrShader, UNIFORM_SSRPROJECTION, ssrProjection);
		GLSL_SetUniformVec4(&tr.ssrShader, UNIFORM_SSRPARAMS, ssrParams);
		GLSL_SetUniformVec4(&tr.ssrShader, UNIFORM_SSRVIEWPORT, ssrViewport);
		GLSL_SetUniformVec4(&tr.ssrShader, UNIFORM_SSRUP, ssrUp);
		qglDrawArrays(GL_TRIANGLES, 0, 3);
	}

	// r_godRays: screen space light shafts. Bright sky pixels (depth 1) are blurred towards the
	// sun's screen position at half resolution (quarterFbo[0], free at this point) and added on top.
#ifndef REND2_RENDMD
	if (r_godRays->integer > 0 && r_godRaysStrength->value > 0.0f && tr.sharpenFbo && tr.quarterFbo[0]
#else /* REND2_RENDMD */
	if (!R_OUT() && r_godRays->integer > 0 && r_godRaysStrength->value > 0.0f && tr.sharpenFbo && tr.quarterFbo[0]
#endif /* REND2_RENDMD */
		&& tr.godRaysShader.program && tr.renderFbo && tr.renderDepthImage
		&& !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL) && !(backEnd.viewParms.flags & VPF_DEPTHSHADOW))
	{
		const float* proj = backEnd.viewParms.projectionMatrix;
		const vec3_t* axis = backEnd.viewParms.ori.axis;
		// sun direction in view space: x = right (-left), y = up, z = forward
		const float sx = -DotProduct(tr.sunDirection, axis[1]);
		const float sy = DotProduct(tr.sunDirection, axis[2]);
		const float sz = DotProduct(tr.sunDirection, axis[0]);
		// shafts fade out as the sun moves behind the camera
		const float facing = Com_Clamp(0.0f, 1.0f, (sz - 0.05f) / 0.35f);
		if (facing > 0.0f)
		{
			const float ndcX = proj[0] * sx / sz - proj[8];
			const float ndcY = proj[5] * sy / sz - proj[9];
			vec4_t sun, params, color;
			VectorSet4(sun,
				dstBox[0] + (ndcX * 0.5f + 0.5f) * dstBox[2],
				dstBox[1] + (ndcY * 0.5f + 0.5f) * dstBox[3],
				(float)glConfig.vidWidth / (float)tr.quarterFbo[0]->width,
				0.85f);
			VectorSet4(params, 0.35f, 0.985f, 0.15f * (float)dstBox[3], 0.0f);
			const float strength = Com_Clamp(0.0f, 2.0f, r_godRaysStrength->value) * facing;
			VectorSet4(color, strength, strength, strength, 1.0f);

			FBO_FastBlit(NULL, dstBox, tr.sharpenFbo, dstBox, GL_COLOR_BUFFER_BIT, GL_NEAREST);
			FBO_Bind(tr.quarterFbo[0]);
			GL_SetViewportAndScissor(0, 0, tr.quarterFbo[0]->width, tr.quarterFbo[0]->height);
			GL_Cull(CT_TWO_SIDED);
			GL_State(GLS_DEPTHTEST_DISABLE);
			GLSL_BindProgram(&tr.godRaysShader);
			GL_BindToTMU(tr.sharpenImage, TB_COLORMAP);
			GL_BindToTMU(tr.renderDepthImage, TB_LIGHTMAP);
			GLSL_SetUniformVec4(&tr.godRaysShader, UNIFORM_GODRAYSUN, sun);
			GLSL_SetUniformVec4(&tr.godRaysShader, UNIFORM_GODRAYPARAMS, params);
			qglDrawArrays(GL_TRIANGLES, 0, 3);

			// the half-res image covers the whole window
			vec4i_t windowBox{ 0, 0, glConfig.vidWidth, glConfig.vidHeight };
			// r_godRays 2: show only the light shafts (debug)
			FBO_FastBlitFromTexture(tr.quarterImage[0], NULL, windowBox, color,
				r_godRays->integer == 2 ? (GLS_SRCBLEND_ONE | GLS_DSTBLEND_ZERO) : (GLS_SRCBLEND_ONE | GLS_DSTBLEND_ONE));
		}
	}

	// r_sharpen (Warzone port): contrast-adaptive sharpening (AMD RCAS) of the finished
	// 3D view, after tone map, SMAA and glow; the HUD is drawn later and stays untouched
	if (r_sharpen->value > 0.0f && tr.sharpenFbo && tr.sharpenShader.program
		&& !(backEnd.refdef.rdflags & RDF_NOWORLDMODEL))
	{
		FBO_FastBlit(NULL, dstBox, tr.sharpenFbo, dstBox, GL_COLOR_BUFFER_BIT, GL_NEAREST);
		FBO_Bind(NULL);
		GL_SetViewportAndScissor(dstBox[0], dstBox[1], dstBox[2], dstBox[3]);
		GL_Cull(CT_TWO_SIDED);
		GL_State(GLS_DEPTHTEST_DISABLE);
		GLSL_BindProgram(&tr.sharpenShader);
		GL_BindToTMU(tr.sharpenImage, TB_COLORMAP);
		GLSL_SetUniformFloat(&tr.sharpenShader, UNIFORM_BLOOMSTRENGTH, Com_Clamp(0.0f, 1.0f, r_sharpen->value));
		qglDrawArrays(GL_TRIANGLES, 0, 3);
	}

	backEnd.framePostProcessed = qtrue;
	FBO_Bind(NULL);
	backEnd.refractionFill = qtrue;
	RB_RenderDrawSurfList(
		backEnd.refdef.drawSurfs + backEnd.refdef.fistDrawSurf,
		backEnd.refdef.numDrawSurfs - tr.refdef.fistDrawSurf);
	backEnd.refractionFill = qfalse;

	return (const void*)(cmd + 1);
}

static const void* RB_BeginTimedBlock(const void* data)
{
	const beginTimedBlockCommand_t* cmd = (const beginTimedBlockCommand_t*)data;
	if (glRefConfig.timerQuery)
	{
		gpuFrame_t* currentFrame = &backEndData->frames[backEndData->realFrameNumber % MAX_FRAMES];
		gpuTimer_t* timer = currentFrame->timers + currentFrame->numTimers++;

		if (cmd->timerHandle >= 0 && currentFrame->numTimers <= MAX_GPU_TIMERS)
		{
			gpuTimedBlock_t* timedBlock = currentFrame->timedBlocks + cmd->timerHandle;
			timedBlock->beginTimer = timer->queryName;
			timedBlock->name = cmd->name;

			currentFrame->numTimedBlocks++;

			qglQueryCounter(timer->queryName, GL_TIMESTAMP);
		}
	}

	return (const void*)(cmd + 1);
}

static const void* RB_EndTimedBlock(const void* data)
{
	const endTimedBlockCommand_t* cmd = (const endTimedBlockCommand_t*)data;
	if (glRefConfig.timerQuery)
	{
		gpuFrame_t* currentFrame = &backEndData->frames[backEndData->realFrameNumber % MAX_FRAMES];
		gpuTimer_t* timer = currentFrame->timers + currentFrame->numTimers++;

		if (cmd->timerHandle >= 0 && currentFrame->numTimers <= MAX_GPU_TIMERS)
		{
			gpuTimedBlock_t* timedBlock = currentFrame->timedBlocks + cmd->timerHandle;
			timedBlock->endTimer = timer->queryName;

			qglQueryCounter(timer->queryName, GL_TIMESTAMP);
		}
	}

	return (const void*)(cmd + 1);
}

/*
=============
RB_DrawSurfs

=============
*/
static const void* RB_DrawSurfs(const void* data) {
	const drawSurfsCommand_t* cmd = nullptr;

	// finish any 2D drawing if needed
	if (tess.numIndexes) {
		RB_EndSurface();
	}

	cmd = (const drawSurfsCommand_t*)data;

	backEnd.refdef = cmd->refdef;
	backEnd.viewParms = cmd->viewParms;

	PROFILE_ZONE_IF("Draw surfs: shadow map view", (backEnd.viewParms.flags & VPF_DEPTHSHADOW) != 0);
	PROFILE_ZONE_IF("Draw surfs: view", (backEnd.viewParms.flags & VPF_DEPTHSHADOW) == 0);

	// simulate cloth on the job workers before anything is drawn (r_threads)
	RB_G2PrepareDrawSurfs(cmd->drawSurfs, cmd->numDrawSurfs);

	// clear the z buffer, set the modelview, etc
	RB_BeginDrawingView();

	if (cmd->numDrawSurfs > 0)
	{
		{
			PROFILE_ZONE("Depth passes (prepass, shadows, SSAO)");
			RB_RenderAllDepthRelatedPasses(cmd->drawSurfs, cmd->numDrawSurfs);
		}
		{
			PROFILE_ZONE("Draw surfs: main pass");
			RB_RenderMainPass(cmd->drawSurfs, cmd->numDrawSurfs);
		}
	}

	RB_G2FinishDrawSurfs();

	return (const void*)(cmd + 1);
}

/*
====================
RB_ExecuteRenderCommands
====================
*/
void RB_ExecuteRenderCommands(const void* data) {
	PROFILE_ZONE("R back end");
	int		t1 = 0, t2 = 0;

	t1 = ri.Milliseconds();

	while (1) {
		data = PADP(data, sizeof(void*));

		switch (*(const int*)data) {
		case RC_SET_COLOR:
			data = RB_SetColor(data);
			break;
		case RC_STRETCH_PIC:
			data = RB_StretchPic(data);
			break;
		case RC_ROTATE_PIC:
			data = RB_RotatePic(data);
			break;
		case RC_ROTATE_PIC2:
			data = RB_RotatePic2(data);
			break;
#ifdef REND2_SP
		case RC_SCISSOR:
			data = RB_Scissor(data);
			break;
#endif
		case RC_DRAW_SURFS:
			data = RB_DrawSurfs(data);
			break;
		case RC_DRAW_BUFFER:
			data = RB_DrawBuffer(data);
			break;
		case RC_SWAP_BUFFERS:
			data = RB_SwapBuffers(data);
			break;
		case RC_SCREENSHOT:
			data = RB_TakeScreenshotCmd(data);
			break;
		case RC_VIDEOFRAME:
			data = RB_TakeVideoFrameCmd(data);
			break;
		case RC_COLORMASK:
			data = RB_ColorMask(data);
			break;
		case RC_CLEARDEPTH:
			data = RB_ClearDepth(data);
			break;
		case RC_CONVOLVECUBEMAP:
			data = RB_PrefilterEnvMap(data);
			break;
		case RC_POSTPROCESS:
			data = RB_PostProcess(data);
			break;
		case RC_BEGIN_TIMED_BLOCK:
			data = RB_BeginTimedBlock(data);
			break;
		case RC_END_TIMED_BLOCK:
			data = RB_EndTimedBlock(data);
			break;
		case RC_END_OF_LIST:
		default:
			// finish any 2D drawing if needed
			if (tess.numIndexes)
				RB_EndSurface();

			// stop rendering
			t2 = ri.Milliseconds();
			backEnd.pc.msec = t2 - t1;
			return;
		}
	}
}