#pragma once

#include <FFGLSDK.h>

/**
    Save and restore the bits of GL state these plugins change that the SDK's
    scoped bindings do not cover. Resolume shares one context between every
    plugin and its own renderer, so a pixel-store setting left behind here
    corrupts somebody else's upload.
*/
namespace somt
{

class ScopedPixelStore
{
public:
	ScopedPixelStore()
	{
		glGetIntegerv( GL_UNPACK_ROW_LENGTH, &unpackRowLength );
		glGetIntegerv( GL_UNPACK_ALIGNMENT, &unpackAlignment );
		glGetIntegerv( GL_PACK_ROW_LENGTH, &packRowLength );
		glGetIntegerv( GL_PACK_ALIGNMENT, &packAlignment );
		glGetIntegerv( GL_PIXEL_UNPACK_BUFFER_BINDING, &unpackBuffer );
		glGetIntegerv( GL_PIXEL_PACK_BUFFER_BINDING, &packBuffer );
	}
	~ScopedPixelStore()
	{
		glPixelStorei( GL_UNPACK_ROW_LENGTH, unpackRowLength );
		glPixelStorei( GL_UNPACK_ALIGNMENT, unpackAlignment );
		glPixelStorei( GL_PACK_ROW_LENGTH, packRowLength );
		glPixelStorei( GL_PACK_ALIGNMENT, packAlignment );
		glBindBuffer( GL_PIXEL_UNPACK_BUFFER, static_cast< GLuint >( unpackBuffer ) );
		glBindBuffer( GL_PIXEL_PACK_BUFFER, static_cast< GLuint >( packBuffer ) );
	}
	ScopedPixelStore( const ScopedPixelStore& ) = delete;
	ScopedPixelStore& operator=( const ScopedPixelStore& ) = delete;

private:
	GLint unpackRowLength = 0, unpackAlignment = 4, packRowLength = 0, packAlignment = 4;
	GLint unpackBuffer = 0, packBuffer = 0;
};

/**
    Everything the host can have bound or set when it calls InitGL,
    ProcessOpenGL or DeInitGL, saved on entry and put back on exit. The SDK's
    Scoped* helpers reset to 0 on exit rather than restoring, so without this
    the host loses its program, VAO, array buffer, texture bindings and
    active unit to every call (InitGL's quad leaves VAO and array buffer at
    0). While it is alive the active unit is 0 and blend, depth, scissor and
    cull are off, so a host that left blending on cannot blend the plugin's
    picture into the target.
*/
class HostGLState
{
public:
	HostGLState()
	{
		glGetIntegerv( GL_CURRENT_PROGRAM, &program );
		glGetIntegerv( GL_ACTIVE_TEXTURE, &activeTexture );
		glGetIntegerv( GL_TEXTURE_BINDING_2D, &textureActive );
		glActiveTexture( GL_TEXTURE0 );
		glGetIntegerv( GL_TEXTURE_BINDING_2D, &texture0 );
		glGetIntegerv( GL_SAMPLER_BINDING, &sampler0 );
		glGetIntegerv( GL_VERTEX_ARRAY_BINDING, &vao );
		glGetIntegerv( GL_ARRAY_BUFFER_BINDING, &arrayBuffer );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFbo );
		glGetIntegerv( GL_RENDERBUFFER_BINDING, &renderbuffer );
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetFloatv( GL_COLOR_CLEAR_VALUE, clearColour );
		blend = glIsEnabled( GL_BLEND );
		depth = glIsEnabled( GL_DEPTH_TEST );
		scissor = glIsEnabled( GL_SCISSOR_TEST );
		cull = glIsEnabled( GL_CULL_FACE );
		glGetIntegerv( GL_BLEND_SRC_RGB, &blendSrcRgb );
		glGetIntegerv( GL_BLEND_DST_RGB, &blendDstRgb );
		glGetIntegerv( GL_BLEND_SRC_ALPHA, &blendSrcAlpha );
		glGetIntegerv( GL_BLEND_DST_ALPHA, &blendDstAlpha );
		glGetIntegerv( GL_BLEND_EQUATION_RGB, &blendEqRgb );
		glGetIntegerv( GL_BLEND_EQUATION_ALPHA, &blendEqAlpha );
		glGetBooleanv( GL_COLOR_WRITEMASK, colourMask );
		if( sampler0 )
			glBindSampler( 0, 0 );
		glDisable( GL_BLEND );
		glDisable( GL_DEPTH_TEST );
		glDisable( GL_SCISSOR_TEST );
		glDisable( GL_CULL_FACE );
		glColorMask( GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE );
	}
	~HostGLState()
	{
		glUseProgram( static_cast< GLuint >( program ) );
		glBindVertexArray( static_cast< GLuint >( vao ) );
		glBindBuffer( GL_ARRAY_BUFFER, static_cast< GLuint >( arrayBuffer ) );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFbo ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFbo ) );
		glBindRenderbuffer( GL_RENDERBUFFER, static_cast< GLuint >( renderbuffer ) );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
		glClearColor( clearColour[ 0 ], clearColour[ 1 ], clearColour[ 2 ], clearColour[ 3 ] );
		set( GL_BLEND, blend );
		set( GL_DEPTH_TEST, depth );
		set( GL_SCISSOR_TEST, scissor );
		set( GL_CULL_FACE, cull );
		glBlendFuncSeparate( static_cast< GLenum >( blendSrcRgb ), static_cast< GLenum >( blendDstRgb ),
		                     static_cast< GLenum >( blendSrcAlpha ), static_cast< GLenum >( blendDstAlpha ) );
		glBlendEquationSeparate( static_cast< GLenum >( blendEqRgb ), static_cast< GLenum >( blendEqAlpha ) );
		glColorMask( colourMask[ 0 ], colourMask[ 1 ], colourMask[ 2 ], colourMask[ 3 ] );
		glActiveTexture( GL_TEXTURE0 );
		glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( texture0 ) );
		glBindSampler( 0, static_cast< GLuint >( sampler0 ) );
		glActiveTexture( static_cast< GLenum >( activeTexture ) );
		glBindTexture( GL_TEXTURE_2D, static_cast< GLuint >( textureActive ) );
	}
	HostGLState( const HostGLState& ) = delete;
	HostGLState& operator=( const HostGLState& ) = delete;

private:
	static void set( GLenum cap, GLboolean on )
	{
		if( on )
			glEnable( cap );
		else
			glDisable( cap );
	}

	GLint program = 0, activeTexture = GL_TEXTURE0, textureActive = 0, texture0 = 0, sampler0 = 0;
	GLint vao = 0, arrayBuffer = 0, drawFbo = 0, readFbo = 0, renderbuffer = 0;
	GLint viewport[ 4 ] = { 0, 0, 0, 0 };
	GLfloat clearColour[ 4 ] = { 0, 0, 0, 0 };
	GLboolean blend = GL_FALSE, depth = GL_FALSE, scissor = GL_FALSE, cull = GL_FALSE;
	GLboolean colourMask[ 4 ] = { GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE };
	GLint blendSrcRgb = GL_ONE, blendDstRgb = GL_ZERO, blendSrcAlpha = GL_ONE, blendDstAlpha = GL_ZERO;
	GLint blendEqRgb = GL_FUNC_ADD, blendEqAlpha = GL_FUNC_ADD;
};

class ScopedViewportAndFramebuffer
{
public:
	ScopedViewportAndFramebuffer()
	{
		glGetIntegerv( GL_VIEWPORT, viewport );
		glGetIntegerv( GL_DRAW_FRAMEBUFFER_BINDING, &drawFbo );
		glGetIntegerv( GL_READ_FRAMEBUFFER_BINDING, &readFbo );
	}
	~ScopedViewportAndFramebuffer()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, static_cast< GLuint >( drawFbo ) );
		glBindFramebuffer( GL_READ_FRAMEBUFFER, static_cast< GLuint >( readFbo ) );
		glViewport( viewport[ 0 ], viewport[ 1 ], viewport[ 2 ], viewport[ 3 ] );
	}
	ScopedViewportAndFramebuffer( const ScopedViewportAndFramebuffer& ) = delete;
	ScopedViewportAndFramebuffer& operator=( const ScopedViewportAndFramebuffer& ) = delete;

private:
	GLint viewport[ 4 ] = { 0, 0, 0, 0 };
	GLint drawFbo = 0, readFbo = 0;
};

} // namespace somt
