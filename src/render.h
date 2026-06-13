#ifndef RENDER_H
#define RENDER_H

typedef struct {
    float a, r, g, b;
} r_color_t;

typedef struct {
     float x0, y0, x1, y1, x2, y2, x3, y3; 
} r_quad_t;

typedef struct {
    float x0, y0, x1, y1;
} r_rect_t;

static inline r_quad_t r_rect_to_quad(r_rect_t r) {
    return (r_quad_t) {
        .x0 = r.x0, .y0 = r.y0,
        .x1 = r.x1, .y1 = r.y0,
        .x2 = r.x0, .y2 = r.y1,
        .x3 = r.x1, .y3 = r.y1,
    };
}

#define COLOR(a, r, g, b) ((r_color_t) { (a), (r), (g), (b) })

#define COLOR_RED ((r_color_t) { 1.0f, 1.0f, 0.0f, 0.0f })
#define COLOR_WHITE ((r_color_t) { 1.0f, 1.0f, 1.0f, 1.0f })

typedef struct {

    int width;
    int height;

    unsigned int vao;
    unsigned int vbo;
    unsigned int ebo;
    unsigned int shader;
    unsigned int texture;

    struct {
        int uResolution;
        int fTexture;
    } uniform;

    struct {
        int count;
        int capacity;
        float *data;
    } vertex;

    struct {
        int count;
        int capacity;
        unsigned int *data;
    } index;

    r_color_t clear_color;

} render_t;

void r_init(render_t *ctx, int width, int height);
void r_delete(render_t *ctx);

void r_load_texture_png(render_t *ctx, const char *filename);

void r_push_rect_texture(render_t *ctx, r_rect_t rect, r_quad_t tex);

void r_push_rect_fill(render_t *ctx, r_rect_t rect, r_color_t color);

void r_push_circle_fill(render_t *ctx, float x, float y, float r, r_color_t c);
void r_push_line_fill(render_t *ctx, float x1, float y1, float x2, float y2, float r, r_color_t c);

void r_draw(render_t *ctx);

#endif
