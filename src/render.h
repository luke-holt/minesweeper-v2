#ifndef RENDER_H
#define RENDER_H

typedef struct {
    float a, r, g, b;
} r_color_t;

typedef struct {
     float x0, y0, x1, y1, x2, y2, x3, y3; 
} r_quad_t;
static inline r_quad_t r_quad_pos_size(float x, float y, float w, float h) {
    return (r_quad_t) {
        .x0 = x, .y0 = y,
        .x1 = x + w, .y1 = y,
        .x2 = x, .y2 = y + h,
        .x3 = x + w, .y3 = y + h,
    };
}
static inline r_quad_t r_quad_p1_p2(float p1x, float p1y, float p2x, float p2y) {
    return (r_quad_t) {
        .x0 = p1x, .y0 = p1y,
        .x1 = p2x, .y1 = p1y,
        .x2 = p1x, .y2 = p2y,
        .x3 = p2x, .y3 = p2y,
    };
}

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
static inline r_quad_t r_quad_scale_x(r_quad_t q, float scale) {
    return (r_quad_t) {
        .x0 = q.x0 * scale, .y0 = q.y0,
        .x1 = q.x1 * scale, .y1 = q.y1,
        .x2 = q.x2 * scale, .y2 = q.y2,
        .x3 = q.x3 * scale, .y3 = q.y3,
    };
}
static inline r_quad_t r_quad_scale_y(r_quad_t q, float scale) {
    return (r_quad_t) {
        .x0 = q.x0, .y0 = q.y0 * scale,
        .x1 = q.x1, .y1 = q.y1 * scale,
        .x2 = q.x2, .y2 = q.y2 * scale,
        .x3 = q.x3, .y3 = q.y3 * scale,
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

    float texture_inv_width;
    float texture_inv_height;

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

} renderer_t;

void r_init(renderer_t *ctx, int width, int height);
void r_delete(renderer_t *ctx);

void r_load_texture_png(renderer_t *ctx, const char *filename);

void r_push_quad_texture(renderer_t *ctx, r_quad_t quad, r_quad_t tex);

void r_push_rect_texture(renderer_t *ctx, r_rect_t rect, r_quad_t tex);

void r_push_rect_fill(renderer_t *ctx, r_rect_t rect, r_color_t color);

void r_push_circle_fill(renderer_t *ctx, float x, float y, float r, r_color_t c);
void r_push_line_fill(renderer_t *ctx, float x1, float y1, float x2, float y2, float r, r_color_t c);

void r_draw(renderer_t *ctx);

#endif
