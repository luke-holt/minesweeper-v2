#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#include "glad/gl.h"

#include "render.h"

#include "util.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

const char *vertex_shader_path = "src/shader.vert";
const char *fragment_shader_path = "src/shader.frag";

#define GL_CALL(_CALL) \
    do { \
        _CALL; \
        GLenum err = glGetError(); \
        if (err != GL_NO_ERROR) \
            die("%s:%d %s() OpenGL error 0x%08X from `%s`", \
                __FILE__, __LINE__, __func__, err, #_CALL); \
    } while (0)

// r_vertex_t data format
// x y z | r g b a | u v (9 attributes)

typedef struct {
    float x, y;
    float r, g, b, a;
    float u, v;

    /*
     * 0.0 | solid quad
     * 1.0 | textured quad
     * 2.0 | circle
     * 3.0 | lines
     */
    float type;
    float radius;

    // line start and stop points
    float length;
} r_vertex_t;

// number of attributes in vertex
#define VERTEX_ATTRIBUTE_COUNT (sizeof(r_vertex_t) / sizeof(float))

// number of vertices in vertex buffer
#define VERTEX_BUFFER_LENGTH (1024 * 1024) // 1MB

static void load_shader_from_memory(renderer_t *ctx, const char *vert, const char *frag);
static GLuint compile_shader(GLenum type, const char *src);
static unsigned int push_vertex(renderer_t *ctx, r_vertex_t v);
static void push_index(renderer_t *ctx, unsigned int index);

void
r_init(renderer_t *ctx, int width, int height)
{
    // set all fields to 0
    *ctx = (renderer_t) {0};

    ctx->width = width;
    ctx->height = height;

    size_t vbo_size = VERTEX_BUFFER_LENGTH * sizeof(*ctx->vertex.data);
    size_t ebo_size = VERTEX_BUFFER_LENGTH * sizeof(*ctx->index.data);

    ctx->vertex.count = 0;
    ctx->vertex.capacity = VERTEX_BUFFER_LENGTH;
    ctx->vertex.data = ecalloc(VERTEX_BUFFER_LENGTH, sizeof(*ctx->vertex.data));

    ctx->index.count = 0;
    ctx->index.capacity = VERTEX_BUFFER_LENGTH;
    ctx->index.data = ecalloc(VERTEX_BUFFER_LENGTH, sizeof(*ctx->index.data));

    // create buffer objects
    GL_CALL(glGenVertexArrays(1, &ctx->vao));
    GL_CALL(glGenBuffers(1, &ctx->vbo));
    GL_CALL(glGenBuffers(1, &ctx->ebo));

    // bind vao
    GL_CALL(glBindVertexArray(ctx->vao));

    // bind vbo and set data
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, ctx->vbo));
    GL_CALL(glBufferData(GL_ARRAY_BUFFER, vbo_size, NULL, GL_DYNAMIC_DRAW));

    GL_CALL(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ctx->ebo));
    GL_CALL(glBufferData(GL_ELEMENT_ARRAY_BUFFER, ebo_size, NULL, GL_DYNAMIC_DRAW));

    // aPos
    GL_CALL(glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, VERTEX_ATTRIBUTE_COUNT * sizeof(float), (void *)0));
    GL_CALL(glEnableVertexAttribArray(0));

    // aColor
    GL_CALL(glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, VERTEX_ATTRIBUTE_COUNT * sizeof(float), (void *)(2 * sizeof(float))));
    GL_CALL(glEnableVertexAttribArray(1));

    // aTexCoord
    GL_CALL(glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, VERTEX_ATTRIBUTE_COUNT * sizeof(float), (void *)(6 * sizeof(float))));
    GL_CALL(glEnableVertexAttribArray(2));

    // aType
    GL_CALL(glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, VERTEX_ATTRIBUTE_COUNT * sizeof(float), (void *)(8 * sizeof(float))));
    GL_CALL(glEnableVertexAttribArray(3));

    // aRadius
    GL_CALL(glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, VERTEX_ATTRIBUTE_COUNT * sizeof(float), (void *)(9 * sizeof(float))));
    GL_CALL(glEnableVertexAttribArray(4));

    // aLength
    GL_CALL(glVertexAttribPointer(5, 1, GL_FLOAT, GL_FALSE, VERTEX_ATTRIBUTE_COUNT * sizeof(float), (void *)(10 * sizeof(float))));
    GL_CALL(glEnableVertexAttribArray(5));

    // unbind vao
    GL_CALL(glBindVertexArray(0));

    // load shader
    {
        char *vs = util_load_file(vertex_shader_path);
        char *fs = util_load_file(fragment_shader_path);
        load_shader_from_memory(ctx, vs, fs);
        free(vs);
        free(fs);
    }

    // locate
    GL_CALL(ctx->uniform.uResolution = glGetUniformLocation(ctx->shader, "uResolution"));
    GL_CALL(ctx->uniform.fTexture = glGetUniformLocation(ctx->shader, "fTexture"));

    // enable blending
    GL_CALL(glEnable(GL_BLEND));
    GL_CALL(glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA));
}

void
r_delete(renderer_t *ctx)
{
    GL_CALL(glDeleteVertexArrays(1, &ctx->vao));
    GL_CALL(glDeleteBuffers(1, &ctx->vbo));
    GL_CALL(glDeleteBuffers(1, &ctx->ebo));
    GL_CALL(glDeleteProgram(ctx->shader));
    free(ctx->vertex.data);
    free(ctx->index.data);
    *ctx = (renderer_t) {0};
}

void
r_draw(renderer_t *ctx)
{
    // prepare framebuffer
    // glBindFrameBuffer(GL_FRAMEBUFFER, framebuffer);
    // glViewport(0, 0, app.width, app.height);
    GL_CALL(glClearColor(ctx->clear_color.r,
                         ctx->clear_color.g,
                         ctx->clear_color.b,
                         ctx->clear_color.a));

    GL_CALL(glClear(GL_COLOR_BUFFER_BIT));

    // bind buffers

    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, ctx->vbo));
    GL_CALL(glBufferSubData(GL_ARRAY_BUFFER, 0, ctx->vertex.capacity * sizeof(*ctx->vertex.data), ctx->vertex.data));

    GL_CALL(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ctx->ebo));
    GL_CALL(glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, ctx->index.capacity * sizeof(*ctx->index.data), ctx->index.data));

    // upload per-frame gpu data
    //  - uniform buffer objects
    //  - textures

    // issue draw calls
    // for many objects
    //  - batch by shader
    //  - batch by material
    //  - minimize state changes
    // modern patterns
    //  - instanced rendering (glDraw * instanced)
    //  - multi-draw indirect
    //  - bindless textures (advanced)
    GL_CALL(glUseProgram(ctx->shader));

    GL_CALL(glUniform2f(ctx->uniform.uResolution, (float)ctx->width, (float)ctx->height));

    GL_CALL(glBindVertexArray(ctx->vao));

    GL_CALL(glBindTexture(GL_TEXTURE_2D, ctx->texture));

    // draw call
    GL_CALL(glDrawElements(GL_TRIANGLES, ctx->index.count, GL_UNSIGNED_INT, 0));

    // post processing
    //  - bloom
    //  - tone mapping
    //  - anti aliasing
    //  - color grading
    // i.e.
    // glBindFrameBuffer(GL_FRAMEBUFFER, 0);
    // glUseProgram(postProcessShader);
    // glBindTexture(GL_TEXTURE_2D, hdrColorBuffer);
    // (?) drawFullscreenTriangle();

    // unbind buffers
    GL_CALL(glBindVertexArray(0));
    GL_CALL(glBindBuffer(GL_ARRAY_BUFFER, 0));
    GL_CALL(glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0));
    GL_CALL(glBindTexture(GL_TEXTURE_2D, 0));

    // clear vertex buffer
    ctx->vertex.count = 0;
    ctx->index.count = 0;
    memset(ctx->vertex.data, 0, ctx->vertex.capacity * sizeof(*ctx->vertex.data));
    memset(ctx->index.data, 0, ctx->index.capacity * sizeof(*ctx->index.data));
}

static void
load_shader_from_memory(renderer_t *ctx, const char *vert, const char *frag)
{
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vert);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, frag);

    GL_CALL(ctx->shader = glCreateProgram());
    GL_CALL(glAttachShader(ctx->shader, vs));
    GL_CALL(glAttachShader(ctx->shader, fs));

    GL_CALL(glLinkProgram(ctx->shader));

    GL_CALL(glDeleteShader(vs));
    GL_CALL(glDeleteShader(fs));
}

void
r_push_rect_texture(renderer_t *ctx, r_rect_t rect, r_quad_t tex)
{
    r_vertex_t v;
    r_quad_t quad;

    // unused
    v.radius = 0.0f;
    v.length = 0.0f;
    v.a = 0.0f; v.r = 0.0f; v.g = 0.0f; v.b = 0.0f;

    // texture type
    v.type = 1.0f;

    unsigned int i0, i1, i2, i3;

    quad = r_rect_to_quad(rect);

    // normalize texcoords
    tex = r_quad_scale_x(tex, ctx->texture_inv_width);
    tex = r_quad_scale_y(tex, ctx->texture_inv_height);

    v.x = quad.x0; v.y = quad.y0;
    v.u = tex.x0; v.v = tex.y0;
    i0 = push_vertex(ctx, v);

    v.x = quad.x1; v.y = quad.y1;
    v.u = tex.x1; v.v = tex.y1;
    i1 = push_vertex(ctx, v);

    v.x = quad.x2; v.y = quad.y2;
    v.u = tex.x2; v.v = tex.y2;
    i2 = push_vertex(ctx, v);

    v.x = quad.x3; v.y = quad.y3;
    v.u = tex.x3; v.v = tex.y3;
    i3 = push_vertex(ctx, v);

    push_index(ctx, i0);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i3);
}

void
r_push_rect_fill(renderer_t *ctx, r_rect_t rect, r_color_t color)
{
    r_vertex_t v;
    r_quad_t quad;

    // unused
    v.u = 0.0f; v.v = 0.0f;
    v.type = 0.0f;
    v.radius = 0.0f;
    v.length = 0.0f;

    // same color for each
    v.a = color.a; v.r = color.r; v.g = color.g; v.b = color.b;

    unsigned int i0, i1, i2, i3;

    quad = r_rect_to_quad(rect);

    v.x = quad.x0; v.y = quad.y0;
    i0 = push_vertex(ctx, v);

    v.x = quad.x1; v.y = quad.y1;
    i1 = push_vertex(ctx, v);

    v.x = quad.x2; v.y = quad.y2;
    i2 = push_vertex(ctx, v);

    v.x = quad.x3; v.y = quad.y3;
    i3 = push_vertex(ctx, v);

    push_index(ctx, i0);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i3);
}

void
r_push_line_fill(renderer_t *ctx, float x1, float y1, float x2, float y2, float r, r_color_t c)
{
    r_vertex_t v;

    // same for each vertex
    v.a = c.a; v.r = c.r; v.g = c.g; v.b = c.b;
    v.type = 3.0f;
    v.radius = r;

    float dx, dy, dist, tx, ty;
    dx = x2 - x1;
    dy = y2 - y1;
    dist = sqrtf(dx * dx + dy * dy);

    dist = fmax(dist, 2 * r);

    v.length = dist;

    // tangent step of length radius
    tx = dy / dist * r;
    ty = -dx / dist * r;

    unsigned int i0, i1, i2, i3;

    v.x = x1 - tx;
    v.y = y1 - ty;
    v.u = 0.0f;
    v.v = -r;
    i0 = push_vertex(ctx, v);

    v.x = x1 + tx;
    v.y = y1 + ty;
    v.u = 0.0f;
    v.v = r;
    i1 = push_vertex(ctx, v);

    v.x = x2 - tx;
    v.y = y2 - ty;
    v.u = dist;
    v.v = -r;
    i2 = push_vertex(ctx, v);

    v.x = x2 + tx;
    v.y = y2 + ty;
    v.u = dist;
    v.v = r;
    i3 = push_vertex(ctx, v);

    push_index(ctx, i0);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i3);
}

void
r_push_circle_fill(renderer_t *ctx, float x, float y, float r, r_color_t c)
{
    r_vertex_t v;

    // unused
    v.length = 0.0f;

    v.a = c.a; v.r = c.r; v.g = c.g; v.b = c.b;
    v.type = 2.0f;
    v.radius = r;

    v.u = x; v.v = y;

    unsigned int i0, i1, i2, i3;

    v.x = x - r; v.y = y - r;
    i0 = push_vertex(ctx, v);

    v.x = x + r; v.y = y - r;
    i1 = push_vertex(ctx, v);

    v.x = x - r; v.y = y + r;
    i2 = push_vertex(ctx, v);

    v.x = x + r; v.y = y + r;
    i3 = push_vertex(ctx, v);

    push_index(ctx, i0);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i3);
}

static GLuint
compile_shader(GLenum type, const char *src)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);

    int ok;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char msg[512];
        glGetShaderInfoLog(shader, 512, NULL, msg);
        die("compile_shader: %s", msg);
    }

    return shader;
}

static unsigned int
push_vertex(renderer_t *ctx, r_vertex_t v)
{
    ASSERT((ctx->vertex.count + VERTEX_ATTRIBUTE_COUNT) <= ctx->vertex.capacity, "vertex buffer full");
    unsigned int index = 0;
    if ((ctx->vertex.count + VERTEX_ATTRIBUTE_COUNT) <= ctx->vertex.capacity) {
        float *p = &ctx->vertex.data[ctx->vertex.count];
        memcpy(p, &v, sizeof(v));
        index = ctx->vertex.count / VERTEX_ATTRIBUTE_COUNT;
        ctx->vertex.count += VERTEX_ATTRIBUTE_COUNT;
    }
    return index;
}

static void
push_index(renderer_t *ctx, unsigned int index)
{
    ASSERT(ctx->index.count < ctx->vertex.capacity, "index buffer full");
    if (ctx->index.count < ctx->vertex.capacity) {
        ctx->index.data[ctx->index.count++] = index;
    }
}

void
r_load_texture_png(renderer_t *ctx, const char *filename)
{
    int width, height, channels, format;
    void *image;

    // load texture data
    image = stbi_load(filename, &width, &height, &channels, 0);
    ASSERT(image, "stbi_load could not load image '%s'", filename);

    switch (channels) {
    case 1: format = GL_RED; break;
    case 3: format = GL_RGB; break;
    case 5: format = GL_RGBA; break;
    default:
        ASSERT(false, "unsupported channel count: %d", channels);
        break;
    }

    ctx->texture_inv_width = 1.0f / (float)width;
    ctx->texture_inv_height = 1.0f / (float)height;

    // texture setup

    glActiveTexture(GL_TEXTURE0);

    glGenTextures(1, &ctx->texture);
    glBindTexture(GL_TEXTURE_2D, ctx->texture);

    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, image);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    stbi_image_free(image);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void
r_push_quad_texture(renderer_t *ctx, r_quad_t quad, r_quad_t tex)
{
    r_vertex_t v;

    // unused
    v.radius = 0.0f;
    v.length = 0.0f;
    v.a = 0.0f; v.r = 0.0f; v.g = 0.0f; v.b = 0.0f;

    // texture type
    v.type = 1.0f;

    unsigned int i0, i1, i2, i3;

    // normalize texcoords
    // TODO put scaling in shader
    tex = r_quad_scale_x(tex, ctx->texture_inv_width);
    tex = r_quad_scale_y(tex, ctx->texture_inv_height);

    v.x = quad.x0; v.y = quad.y0;
    v.u = tex.x0; v.v = tex.y0;
    i0 = push_vertex(ctx, v);

    v.x = quad.x1; v.y = quad.y1;
    v.u = tex.x1; v.v = tex.y1;
    i1 = push_vertex(ctx, v);

    v.x = quad.x2; v.y = quad.y2;
    v.u = tex.x2; v.v = tex.y2;
    i2 = push_vertex(ctx, v);

    v.x = quad.x3; v.y = quad.y3;
    v.u = tex.x3; v.v = tex.y3;
    i3 = push_vertex(ctx, v);

    push_index(ctx, i0);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i1);
    push_index(ctx, i2);
    push_index(ctx, i3);
}
