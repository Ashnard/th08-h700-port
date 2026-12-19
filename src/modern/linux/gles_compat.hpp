#pragma once

// Minimal OpenGL ES 3 compatibility layer for the D3D8 immediate-mode
// renderer. TH08's D3D8 adapter already transforms vertices on the CPU; this
// layer replaces the remaining fixed-function calls with one small shader and
// a streaming vertex buffer.

#include <GLES3/gl3.h>
#include <SDL.h>

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <vector>

#ifndef GL_TEXTURE_2D
#define GL_TEXTURE_2D 0x0DE1
#endif
#ifndef GL_ALPHA_TEST
#define GL_ALPHA_TEST 0x0BC0
#endif
#ifndef GL_FOG
#define GL_FOG 0x0B60
#endif
#ifndef GL_LIGHTING
#define GL_LIGHTING 0x0B50
#endif
#ifndef GL_CLAMP
#define GL_CLAMP GL_CLAMP_TO_EDGE
#endif
#ifndef GL_QUADS
#define GL_QUADS 0x0007
#endif
#ifndef GL_BACK
#define GL_BACK 0x0405
#endif
#ifndef GL_MODELVIEW
#define GL_MODELVIEW 0x1700
#endif
#ifndef GL_PROJECTION
#define GL_PROJECTION 0x1701
#endif
#ifndef GL_ALL_ATTRIB_BITS
#define GL_ALL_ATTRIB_BITS 0xFFFFFFFFu
#endif
#ifndef GL_LOWER_LEFT
#define GL_LOWER_LEFT 0x8CA1
#endif
#ifndef GL_UPPER_LEFT
#define GL_UPPER_LEFT 0x8CA2
#endif
#ifndef GL_NEGATIVE_ONE_TO_ONE
#define GL_NEGATIVE_ONE_TO_ONE 0x935E
#endif
#ifndef GL_CLIP_ORIGIN
#define GL_CLIP_ORIGIN 0x935C
#endif

// Texture environment constants used by the fixed-function adapter.
#define GL_TEXTURE_ENV 0x2300
#define GL_TEXTURE_ENV_MODE 0x2200
#define GL_TEXTURE_ENV_COLOR 0x2201
#define GL_COMBINE 0x8570
#define GL_COMBINE_RGB 0x8571
#define GL_COMBINE_ALPHA 0x8572
#define GL_SOURCE0_RGB 0x8580
#define GL_SOURCE1_RGB 0x8581
#define GL_SOURCE2_RGB 0x8582
#define GL_SOURCE0_ALPHA 0x8588
#define GL_SOURCE1_ALPHA 0x8589
#define GL_SOURCE2_ALPHA 0x858A
#define GL_OPERAND0_RGB 0x8590
#define GL_OPERAND1_RGB 0x8591
#define GL_OPERAND2_RGB 0x8592
#define GL_OPERAND0_ALPHA 0x8598
#define GL_OPERAND1_ALPHA 0x8599
#define GL_OPERAND2_ALPHA 0x859A
#define GL_PRIMARY_COLOR 0x8577
#define GL_CONSTANT 0x8576
#define GL_PREVIOUS 0x8578
#ifndef GL_TEXTURE
#define GL_TEXTURE 0x1702
#endif
#ifndef GL_REPLACE
#define GL_REPLACE 0x1E01
#endif
#ifndef GL_MODULATE
#define GL_MODULATE 0x2100
#endif
#ifndef GL_ADD
#define GL_ADD 0x0104
#endif
#ifndef GL_SRC_COLOR
#define GL_SRC_COLOR 0x0300
#endif
#ifndef GL_SRC_ALPHA
#define GL_SRC_ALPHA 0x0302
#endif
#define GL_FOG_COLOR 0x0B66
#define GL_FOG_START 0x0B63
#define GL_FOG_END 0x0B64
#define GL_FOG_MODE 0x0B65
#define GL_FOG_COORDINATE_SOURCE 0x8450
#define GL_FOG_COORDINATE 0x8451
#ifndef GL_LINEAR
#define GL_LINEAR 0x2601
#endif

namespace GlesCompat
{

struct State
{
    bool texture2D = false;
    bool alphaTest = false;
    bool fog = false;
    GLenum alphaFunc = GL_ALWAYS;
    GLfloat alphaRef = 0.0f;
    GLfloat fogColor[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    GLfloat fogStart = 0.0f;
    GLfloat fogEnd = 1.0f;
    GLenum colorOp = GL_MODULATE;
    GLenum colorArg1 = GL_TEXTURE;
    GLenum colorArg2 = GL_PRIMARY_COLOR;
    GLenum alphaOp = GL_MODULATE;
    GLenum alphaArg1 = GL_TEXTURE;
    GLenum alphaArg2 = GL_PRIMARY_COLOR;
    GLenum colorOperand = GL_SRC_COLOR;
    GLenum alphaOperand = GL_SRC_ALPHA;
    GLfloat textureFactor[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    GLfloat viewport[4] = {0.0f, 0.0f, 640.0f, 480.0f};
};

struct Vertex
{
    GLfloat position[3];
    GLubyte color[4];
    GLfloat texCoord[2];
    GLfloat fogCoord;
};

inline State &GetState()
{
    static State state;
    return state;
}

inline std::vector<Vertex> &GetVertices()
{
    static std::vector<Vertex> vertices;
    return vertices;
}

inline GLenum &GetPrimitive()
{
    static GLenum primitive = 0;
    return primitive;
}

inline GLubyte *GetColor()
{
    static GLubyte color[4] = {255, 255, 255, 255};
    return color;
}

inline GLfloat *GetTexCoord()
{
    static GLfloat texCoord[2] = {0.0f, 0.0f};
    return texCoord;
}

inline GLfloat &GetFogCoord()
{
    static GLfloat fog = 0.0f;
    return fog;
}

void Init();
void Shutdown();
bool Ready();
void Draw();
extern unsigned long FrameDraws;
extern unsigned long FrameVertices;

} // namespace GlesCompat

inline void glBegin(GLenum mode)
{
    GlesCompat::GetVertices().clear();
    GlesCompat::GetPrimitive() = mode;
}

inline void glEnd()
{
    GlesCompat::Draw();
    GlesCompat::GetVertices().clear();
    GlesCompat::GetPrimitive() = 0;
}

inline void glColor4ub(GLubyte r, GLubyte g, GLubyte b, GLubyte a)
{
    GLubyte *color = GlesCompat::GetColor();
    color[0] = r;
    color[1] = g;
    color[2] = b;
    color[3] = a;
}

inline void glTexCoord2f(GLfloat s, GLfloat t)
{
    GLfloat *texCoord = GlesCompat::GetTexCoord();
    texCoord[0] = s;
    texCoord[1] = t;
}

inline void glFogCoordf(GLfloat fog)
{
    GlesCompat::GetFogCoord() = fog;
}

inline void glVertex4f(GLfloat x, GLfloat y, GLfloat z, GLfloat)
{
    GlesCompat::Vertex vertex;
    vertex.position[0] = x;
    vertex.position[1] = y;
    vertex.position[2] = z;
    memcpy(vertex.color, GlesCompat::GetColor(), sizeof(vertex.color));
    memcpy(vertex.texCoord, GlesCompat::GetTexCoord(), sizeof(vertex.texCoord));
    vertex.fogCoord = GlesCompat::GetFogCoord();
    GlesCompat::GetVertices().push_back(vertex);
}

inline void glVertex3f(GLfloat x, GLfloat y, GLfloat z)
{
    glVertex4f(x, y, z, 1.0f);
}

inline void glVertex2f(GLfloat x, GLfloat y)
{
    glVertex4f(x, y, 0.0f, 1.0f);
}

inline void glMatrixMode(GLenum)
{
}
inline void glLoadIdentity()
{
}
inline void glOrtho(double, double, double, double, double, double)
{
}
inline void glPushMatrix()
{
}
inline void glPopMatrix()
{
}
inline void glPushAttrib(GLbitfield)
{
}
inline void glPopAttrib()
{
}
inline void glDrawBuffer(GLenum)
{
}
inline void glClearDepth(double depth)
{
    glClearDepthf(static_cast<GLfloat>(depth));
}

inline void glAlphaFunc(GLenum function, GLfloat reference)
{
    GlesCompat::State &state = GlesCompat::GetState();
    state.alphaFunc = function;
    state.alphaRef = reference;
}

inline void glFogf(GLenum parameter, GLfloat value)
{
    GlesCompat::State &state = GlesCompat::GetState();
    if (parameter == GL_FOG_START)
        state.fogStart = value;
    else if (parameter == GL_FOG_END)
        state.fogEnd = value;
}

inline void glFogi(GLenum, GLint)
{
}

inline void glFogfv(GLenum parameter, const GLfloat *values)
{
    if (parameter == GL_FOG_COLOR)
        memcpy(GlesCompat::GetState().fogColor, values, sizeof(GlesCompat::GetState().fogColor));
}

inline void glTexEnvi(GLenum target, GLenum parameter, GLint value)
{
    if (target != GL_TEXTURE_ENV)
        return;
    GlesCompat::State &state = GlesCompat::GetState();
    switch (parameter)
    {
    case GL_TEXTURE_ENV_MODE:
        if (value == GL_REPLACE)
        {
            state.colorOp = GL_REPLACE;
            state.alphaOp = GL_REPLACE;
            state.colorArg1 = GL_TEXTURE;
            state.alphaArg1 = GL_TEXTURE;
        }
        else if (value == GL_MODULATE || value == GL_ADD)
        {
            state.colorOp = static_cast<GLenum>(value);
            state.alphaOp = static_cast<GLenum>(value);
        }
        break;
    case GL_COMBINE_RGB:
        state.colorOp = static_cast<GLenum>(value);
        break;
    case GL_COMBINE_ALPHA:
        state.alphaOp = static_cast<GLenum>(value);
        break;
    case GL_SOURCE0_RGB:
        state.colorArg1 = static_cast<GLenum>(value);
        break;
    case GL_SOURCE1_RGB:
        state.colorArg2 = static_cast<GLenum>(value);
        break;
    case GL_SOURCE0_ALPHA:
        state.alphaArg1 = static_cast<GLenum>(value);
        break;
    case GL_SOURCE1_ALPHA:
        state.alphaArg2 = static_cast<GLenum>(value);
        break;
    case GL_OPERAND0_RGB:
        state.colorOperand = static_cast<GLenum>(value);
        break;
    case GL_OPERAND0_ALPHA:
        state.alphaOperand = static_cast<GLenum>(value);
        break;
    default:
        break;
    }
}

inline void glTexEnvfv(GLenum target, GLenum parameter, const GLfloat *values)
{
    if (target == GL_TEXTURE_ENV && parameter == GL_TEXTURE_ENV_COLOR)
        memcpy(GlesCompat::GetState().textureFactor, values, sizeof(GlesCompat::GetState().textureFactor));
}

inline void GlesCompat_glEnable(GLenum capability)
{
    GlesCompat::State &state = GlesCompat::GetState();
    switch (capability)
    {
    case GL_TEXTURE_2D:
        state.texture2D = true;
        return;
    case GL_ALPHA_TEST:
        state.alphaTest = true;
        return;
    case GL_FOG:
        state.fog = true;
        return;
    case GL_LIGHTING:
        return;
    default:
        glEnable(capability);
        return;
    }
}

inline void GlesCompat_glDisable(GLenum capability)
{
    GlesCompat::State &state = GlesCompat::GetState();
    switch (capability)
    {
    case GL_TEXTURE_2D:
        state.texture2D = false;
        return;
    case GL_ALPHA_TEST:
        state.alphaTest = false;
        return;
    case GL_FOG:
        state.fog = false;
        return;
    case GL_LIGHTING:
        return;
    default:
        glDisable(capability);
        return;
    }
}

inline void GlesCompat_glViewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    GlesCompat::State &state = GlesCompat::GetState();
    state.viewport[0] = static_cast<GLfloat>(x);
    state.viewport[1] = static_cast<GLfloat>(y);
    state.viewport[2] = static_cast<GLfloat>(width);
    state.viewport[3] = static_cast<GLfloat>(height);
    glViewport(x, y, width, height);
}

#define glEnable GlesCompat_glEnable
#define glDisable GlesCompat_glDisable
#define glViewport GlesCompat_glViewport
