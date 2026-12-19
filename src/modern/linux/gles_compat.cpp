#include "gles_compat.hpp"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

namespace GlesCompat
{

unsigned long FrameDraws = 0;
unsigned long FrameVertices = 0;

namespace
{
GLuint program = 0;
GLuint vertexArray = 0;
GLuint vertexBuffer = 0;
GLint uViewport = -1;
GLint uUseTexture = -1;
GLint uTexture = -1;
GLint uColorOp = -1;
GLint uColorArg1 = -1;
GLint uColorArg2 = -1;
GLint uAlphaOp = -1;
GLint uAlphaArg1 = -1;
GLint uAlphaArg2 = -1;
GLint uColorOperand = -1;
GLint uAlphaOperand = -1;
GLint uTextureFactor = -1;
GLint uAlphaTest = -1;
GLint uAlphaFunc = -1;
GLint uAlphaRef = -1;
GLint uFogEnabled = -1;
GLint uFogColor = -1;
GLint uFogStart = -1;
GLint uFogEnd = -1;
State lastUniformState;
bool haveLastUniformState = false;

const char *vertexSource =
    "#version 300 es\n"
    "layout(location = 0) in vec3 a_Position;\n"
    "layout(location = 1) in vec4 a_Color;\n"
    "layout(location = 2) in vec2 a_TexCoord;\n"
    "layout(location = 3) in float a_FogCoord;\n"
    "uniform vec4 u_Viewport;\n"
    "out vec4 v_Color;\n"
    "out vec2 v_TexCoord;\n"
    "out float v_FogCoord;\n"
    "void main() {\n"
    "    vec2 ndc;\n"
    "    ndc.x = (a_Position.x - u_Viewport.x) / u_Viewport.z * 2.0 - 1.0;\n"
    "    ndc.y = 1.0 - (a_Position.y - u_Viewport.y) / u_Viewport.w * 2.0;\n"
    "    gl_Position = vec4(ndc, a_Position.z, 1.0);\n"
    "    v_Color = a_Color;\n"
    "    v_TexCoord = a_TexCoord;\n"
    "    v_FogCoord = a_FogCoord;\n"
    "}\n";

const char *fragmentSource =
    "#version 300 es\n"
    "precision mediump float;\n"
    "uniform sampler2D u_Texture;\n"
    "uniform int u_UseTexture;\n"
    "uniform int u_ColorOp;\n"
    "uniform int u_ColorArg1;\n"
    "uniform int u_ColorArg2;\n"
    "uniform int u_AlphaOp;\n"
    "uniform int u_AlphaArg1;\n"
    "uniform int u_AlphaArg2;\n"
    "uniform int u_ColorOperand;\n"
    "uniform int u_AlphaOperand;\n"
    "uniform vec4 u_TextureFactor;\n"
    "uniform int u_AlphaTest;\n"
    "uniform int u_AlphaFunc;\n"
    "uniform float u_AlphaRef;\n"
    "uniform int u_FogEnabled;\n"
    "uniform vec4 u_FogColor;\n"
    "uniform float u_FogStart;\n"
    "uniform float u_FogEnd;\n"
    "in vec4 v_Color;\n"
    "in vec2 v_TexCoord;\n"
    "in float v_FogCoord;\n"
    "out vec4 fragColor;\n"
    "vec4 sourceFor(int which) {\n"
    "    if (which == 0) return u_UseTexture != 0 ? texture(u_Texture, v_TexCoord) : vec4(1.0);\n"
    "    if (which == 1) return v_Color;\n"
    "    return u_TextureFactor;\n"
    "}\n"
    "vec3 colorOperand(vec4 value, int operand) {\n"
    "    return operand == 1 ? vec3(value.a) : value.rgb;\n"
    "}\n"
    "float alphaOperand(vec4 value, int operand) {\n"
    "    return operand == 1 ? value.a : value.r;\n"
    "}\n"
    "vec3 combineColor(vec3 a, vec3 b, int op) {\n"
    "    if (op == 2) return a;\n"
    "    if (op == 1) return a + b;\n"
    "    return a * b;\n"
    "}\n"
    "float combineAlpha(float a, float b, int op) {\n"
    "    if (op == 2) return a;\n"
    "    if (op == 1) return a + b;\n"
    "    return a * b;\n"
    "}\n"
    "bool alphaPasses(float alpha) {\n"
    "    if (u_AlphaTest == 0) return true;\n"
    "    if (u_AlphaFunc == 0x0200) return false;\n"
    "    if (u_AlphaFunc == 0x0201) return alpha < u_AlphaRef;\n"
    "    if (u_AlphaFunc == 0x0202) return alpha == u_AlphaRef;\n"
    "    if (u_AlphaFunc == 0x0203) return alpha <= u_AlphaRef;\n"
    "    if (u_AlphaFunc == 0x0204) return alpha > u_AlphaRef;\n"
    "    if (u_AlphaFunc == 0x0205) return alpha != u_AlphaRef;\n"
    "    if (u_AlphaFunc == 0x0206) return alpha >= u_AlphaRef;\n"
    "    return true;\n"
    "}\n"
    "void main() {\n"
    "    vec4 first = sourceFor(u_ColorArg1);\n"
    "    vec4 second = sourceFor(u_ColorArg2);\n"
    "    float alphaFirst = alphaOperand(sourceFor(u_AlphaArg1), u_AlphaOperand);\n"
    "    float alphaSecond = alphaOperand(sourceFor(u_AlphaArg2), u_AlphaOperand);\n"
    "    vec3 rgb = combineColor(colorOperand(first, u_ColorOperand),\n"
    "                            colorOperand(second, u_ColorOperand), u_ColorOp);\n"
    "    float alpha = combineAlpha(alphaFirst, alphaSecond, u_AlphaOp);\n"
    "    if (!alphaPasses(alpha)) discard;\n"
    "    vec4 color = vec4(rgb, alpha);\n"
    "    if (u_FogEnabled != 0) {\n"
    "        float fog = clamp((u_FogEnd - v_FogCoord) / (u_FogEnd - u_FogStart), 0.0, 1.0);\n"
    "        color.rgb = mix(u_FogColor.rgb, color.rgb, fog);\n"
    "    }\n"
    "    fragColor = color;\n"
    "}\n";

GLuint Compile(GLenum type, const char *source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[4096];
        GLsizei length = 0;
        glGetShaderInfoLog(shader, sizeof(log), &length, log);
        fprintf(stderr, "th08-gles: shader compile failed: %.*s\n", (int)length, log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

int ArgumentIndex(GLenum argument)
{
    if (argument == GL_TEXTURE)
        return 0;
    if (argument == GL_CONSTANT)
        return 2;
    return 1;
}

int OperationIndex(GLenum operation)
{
    if (operation == GL_REPLACE)
        return 2;
    if (operation == GL_ADD)
        return 1;
    return 0;
}

int OperandIndex(GLenum operand)
{
    return operand == GL_SRC_ALPHA ? 1 : 0;
}

} // namespace

bool Ready()
{
    return program != 0;
}

void Init()
{
    if (program != 0)
        return;

    GLuint vertexShader = Compile(GL_VERTEX_SHADER, vertexSource);
    GLuint fragmentShader = Compile(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0)
    {
        if (vertexShader != 0)
            glDeleteShader(vertexShader);
        if (fragmentShader != 0)
            glDeleteShader(fragmentShader);
        return;
    }

    program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLint success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        char log[4096];
        GLsizei length = 0;
        glGetProgramInfoLog(program, sizeof(log), &length, log);
        fprintf(stderr, "th08-gles: program link failed: %.*s\n", (int)length, log);
        glDeleteProgram(program);
        program = 0;
        return;
    }

    glUseProgram(program);
    uViewport = glGetUniformLocation(program, "u_Viewport");
    uUseTexture = glGetUniformLocation(program, "u_UseTexture");
    uTexture = glGetUniformLocation(program, "u_Texture");
    uColorOp = glGetUniformLocation(program, "u_ColorOp");
    uColorArg1 = glGetUniformLocation(program, "u_ColorArg1");
    uColorArg2 = glGetUniformLocation(program, "u_ColorArg2");
    uAlphaOp = glGetUniformLocation(program, "u_AlphaOp");
    uAlphaArg1 = glGetUniformLocation(program, "u_AlphaArg1");
    uAlphaArg2 = glGetUniformLocation(program, "u_AlphaArg2");
    uColorOperand = glGetUniformLocation(program, "u_ColorOperand");
    uAlphaOperand = glGetUniformLocation(program, "u_AlphaOperand");
    uTextureFactor = glGetUniformLocation(program, "u_TextureFactor");
    uAlphaTest = glGetUniformLocation(program, "u_AlphaTest");
    uAlphaFunc = glGetUniformLocation(program, "u_AlphaFunc");
    uAlphaRef = glGetUniformLocation(program, "u_AlphaRef");
    uFogEnabled = glGetUniformLocation(program, "u_FogEnabled");
    uFogColor = glGetUniformLocation(program, "u_FogColor");
    uFogStart = glGetUniformLocation(program, "u_FogStart");
    uFogEnd = glGetUniformLocation(program, "u_FogEnd");
    if (uTexture >= 0)
        glUniform1i(uTexture, 0);
    haveLastUniformState = false;

    glGenVertexArrays(1, &vertexArray);
    glGenBuffers(1, &vertexBuffer);
    glBindVertexArray(vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, color)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, texCoord)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void *>(offsetof(Vertex, fogCoord)));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    fprintf(stderr, "th08-gles: GL_VERSION=%s GL_RENDERER=%s t=%u\n",
            reinterpret_cast<const char *>(glGetString(GL_VERSION)),
            reinterpret_cast<const char *>(glGetString(GL_RENDERER)),
            SDL_GetTicks());
    fprintf(stderr, "th08-gles: GLES3 renderer initialized t=%u\n", SDL_GetTicks());
}

void Shutdown()
{
    if (vertexBuffer != 0)
    {
        glDeleteBuffers(1, &vertexBuffer);
        vertexBuffer = 0;
    }
    if (vertexArray != 0)
    {
        glDeleteVertexArrays(1, &vertexArray);
        vertexArray = 0;
    }
    if (program != 0)
    {
        glDeleteProgram(program);
        program = 0;
    }
    FrameDraws = 0;
    FrameVertices = 0;
}

void Draw()
{
    std::vector<Vertex> &vertices = GetVertices();
    GLenum primitive = GetPrimitive();
    if (program == 0 || primitive == 0 || vertices.empty())
        return;

    if (primitive == GL_QUADS)
    {
        // A convex quad can be drawn as a fan without allocating a second
        // 6-vertex triangle list on every sprite.  Bullets are almost all
        // quads, so this removes a hot per-draw allocation/copy.
        primitive = GL_TRIANGLE_FAN;
    }

    State &state = GetState();
    if (!haveLastUniformState || memcmp(&state, &lastUniformState, sizeof(State)) != 0)
    {
        glUniform4fv(uViewport, 1, state.viewport);
        glUniform1i(uUseTexture, state.texture2D ? 1 : 0);
        glUniform1i(uColorOp, OperationIndex(state.colorOp));
        glUniform1i(uColorArg1, ArgumentIndex(state.colorArg1));
        glUniform1i(uColorArg2, ArgumentIndex(state.colorArg2));
        glUniform1i(uAlphaOp, OperationIndex(state.alphaOp));
        glUniform1i(uAlphaArg1, ArgumentIndex(state.alphaArg1));
        glUniform1i(uAlphaArg2, ArgumentIndex(state.alphaArg2));
        glUniform1i(uColorOperand, OperandIndex(state.colorOperand));
        glUniform1i(uAlphaOperand, OperandIndex(state.alphaOperand));
        glUniform4fv(uTextureFactor, 1, state.textureFactor);
        glUniform1i(uAlphaTest, state.alphaTest ? 1 : 0);
        glUniform1i(uAlphaFunc, static_cast<int>(state.alphaFunc));
        glUniform1f(uAlphaRef, state.alphaRef);
        glUniform1i(uFogEnabled, state.fog ? 1 : 0);
        glUniform4fv(uFogColor, 1, state.fogColor);
        glUniform1f(uFogStart, state.fogStart);
        glUniform1f(uFogEnd, state.fogEnd);
        lastUniformState = state;
        haveLastUniformState = true;
    }

    glBindVertexArray(vertexArray);
    glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STREAM_DRAW);

    glDrawArrays(primitive, 0, static_cast<GLsizei>(vertices.size()));
    FrameDraws++;
    FrameVertices += static_cast<unsigned long>(vertices.size());
}

} // namespace GlesCompat
