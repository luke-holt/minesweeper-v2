#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>

#include <SDL3/SDL.h>

#include "glad/gl.h"
#include "util.h"
#include "render.h"
#include "tilemap.h"

typedef struct { uint64_t start, end; } pc_t;
void pc_tick(pc_t *pc) {
    pc->start = pc->end;
    pc->end = SDL_GetPerformanceCounter();
}
float pc_elapsed(pc_t pc) {
    return (float)(pc.end - pc.start) / (float)SDL_GetPerformanceFrequency();
}

#define MINEFIELD_WIDTH (9u)
#define MINEFIELD_HEIGHT (9u)
typedef struct {

    struct {
        int mine_px_width;
        int mine_px_height;
        int border_px;
        int top_bar_px_height;
        int window_width_px;
        int window_height_px;
    } dims;

    struct {
        r_quad_t quads[8];
        r_quad_t textures[8];
    } frame;

    int minefield_state[MINEFIELD_WIDTH][MINEFIELD_HEIGHT];

    struct {
        r_quad_t digit0;
        r_quad_t digit1;
        r_quad_t digit2;
        r_quad_t digit3;
        r_quad_t digit4;
        r_quad_t digit5;
        r_quad_t face;
    } ui;

} minesweeper_t;
static void minesweeper_init(minesweeper_t *m, int tiles_x, int tiles_y);
static void minesweeper_draw_frame(minesweeper_t *m, renderer_t *renderer);
static void minesweeper_draw_mines(minesweeper_t *m, renderer_t *renderer);
static void minesweeper_draw_status(minesweeper_t *m, renderer_t *renderer);

typedef struct {
    int width;
    int height;
    SDL_Window *window;
    SDL_GLContext gl_context;
} window_t;
static void window_init(window_t *window, int width, int height, const char *name);

static inline bool should_quit(void);

typedef struct {
    renderer_t renderer;
    window_t window;
} app_state_t;
static app_state_t app = {0};

int
main(void)
{
    minesweeper_t minesweeper;

    minesweeper_init(&minesweeper, 9, 9);
    window_init(&app.window, minesweeper.dims.window_width_px, minesweeper.dims.window_height_px, "Minesweeper");
    r_init(&app.renderer, minesweeper.dims.window_width_px, minesweeper.dims.window_height_px);
    app.renderer.clear_color = COLOR(1.0f, 0.16f, 0.19f, 0.39f);
    r_load_texture_png(&app.renderer, "src/tilemap.png");

    // main loop

    pc_t frame_timer;

    while (!should_quit()) {

        // start of frame
        pc_tick(&frame_timer);

        minesweeper_draw_frame(&minesweeper, &app.renderer);
        minesweeper_draw_mines(&minesweeper, &app.renderer);
        minesweeper_draw_status(&minesweeper, &app.renderer);

        r_draw(&app.renderer);

        // present frame
        SDL_GL_SwapWindow(app.window.window);

        // end of frame
        pc_tick(&frame_timer);

        int frame_time = (1000 / 15);
        int actual = (frame_timer.end - frame_timer.start);
        if (frame_time > actual) {
            SDL_Delay(frame_time - actual);
        }
    }

    // cleanup

    r_delete(&app.renderer);

    // window_delete
    SDL_GL_DestroyContext(app.window.gl_context);
    SDL_DestroyWindow(app.window.window);
    SDL_Quit();

    return 0;
}

static void
window_init(window_t *window, int width, int height, const char *name)
{
    // create window and gl context

    int ok;

    ok = SDL_Init(SDL_INIT_VIDEO);

    if (!ok) {
        SDL_Log("SDL_Init: %s\n", SDL_GetError());
        exit(1);
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    window->window = SDL_CreateWindow(name, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

    if (!window->window) {
        SDL_Log("SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        exit(1);
    }

    window->gl_context = SDL_GL_CreateContext(window->window);
    if (!window->gl_context) {
        SDL_Log("SDL_GL_CreateContext: %s\n", SDL_GetError());
        SDL_DestroyWindow(window->window);
        SDL_Quit();
        exit(1);
    }

    // ok = gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress);
    ok = gladLoadGL((GLADloadfunc)SDL_GL_GetProcAddress);
    if (!ok) {
        printf("gladLoadGLLoader: failed\n");
        exit(1);
    }

    SDL_GL_MakeCurrent(window->window, window->gl_context);
    SDL_GL_SetSwapInterval(1); // enable vsync

    // glViewport(0, 0, width, height);

    // glEnable(GL_DEPTH_TEST);
    // glEnable(GL_CULL_FACE);
    // glCullFace(GL_BACK);
}

static bool
should_quit(void)
{
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        if (e.type == SDL_EVENT_QUIT) {
            return true;
        }
        if (e.type == SDL_EVENT_KEY_DOWN) {
            if (e.key.key == SDLK_ESCAPE) {
                return true;
            }
        }
    }
    return false;
}

static void
minesweeper_init(minesweeper_t *m, int tiles_x, int tiles_y)
{
    int mine_size_px = 16;
    int border_px = 10;
    int top_bar_px_height = 52;
    int scw, sch;

    m->dims.mine_px_width = mine_size_px;
    m->dims.mine_px_height = mine_size_px;
    m->dims.border_px = border_px;
    m->dims.top_bar_px_height = top_bar_px_height;

    scw = border_px * 2 + mine_size_px * tiles_x;
    sch = top_bar_px_height + border_px + mine_size_px * tiles_y;

    m->dims.window_width_px = scw;
    m->dims.window_height_px = sch;

    // frame

    m->frame.textures[0] = tilemap_get_texcoords(TILE_FRAME_TOP_LEFT);
    m->frame.textures[1] = tilemap_get_texcoords(TILE_FRAME_TOP_MID);
    m->frame.textures[2] = tilemap_get_texcoords(TILE_FRAME_TOP_RIGHT);
    m->frame.textures[3] = tilemap_get_texcoords(TILE_FRAME_BOT_LEFT);
    m->frame.textures[4] = tilemap_get_texcoords(TILE_FRAME_BOT_MID);
    m->frame.textures[5] = tilemap_get_texcoords(TILE_FRAME_BOT_RIGHT);
    m->frame.textures[6] = tilemap_get_texcoords(TILE_FRAME_SIDE_LEFT);
    m->frame.textures[7] = tilemap_get_texcoords(TILE_FRAME_SIDE_RIGHT);

    m->frame.quads[0] = r_quad_p1_p2(0, 0, border_px, top_bar_px_height);
    m->frame.quads[1] = r_quad_p1_p2(border_px, 0, scw - border_px, top_bar_px_height);
    m->frame.quads[2] = r_quad_p1_p2(scw - border_px, 0, scw, top_bar_px_height);

    m->frame.quads[3] = r_quad_p1_p2(0, sch - border_px, border_px, sch);
    m->frame.quads[4] = r_quad_p1_p2(border_px, sch - border_px, scw - border_px, sch);
    m->frame.quads[5] = r_quad_p1_p2(scw - border_px, sch - border_px, scw, sch);

    m->frame.quads[6] = r_quad_p1_p2(0, top_bar_px_height, border_px, sch - border_px);
    m->frame.quads[7] = r_quad_p1_p2(scw - border_px, top_bar_px_height, scw, sch - border_px);

    // minefield state

    for (int i = 0; i < MINEFIELD_WIDTH; i++) {
        for (int j = 0; j < MINEFIELD_HEIGHT; j++) {
            m->minefield_state[i][j] = TILE_CELL_UNKNOWN;
        }
    }

    // ui quads

    int offset_x = 16;
    int offset_y = 14;

    m->ui.digit0 = r_quad_pos_size(offset_x + 13 * 0, offset_y, 13, 23);
    m->ui.digit1 = r_quad_pos_size(offset_x + 13 * 1, offset_y, 13, 23);
    m->ui.digit2 = r_quad_pos_size(offset_x + 13 * 2, offset_y, 13, 23);
    m->ui.digit3 = r_quad_pos_size(m->dims.window_width_px - offset_x - 13 * 3, offset_y, 13, 23);
    m->ui.digit4 = r_quad_pos_size(m->dims.window_width_px - offset_x - 13 * 2, offset_y, 13, 23);
    m->ui.digit5 = r_quad_pos_size(m->dims.window_width_px - offset_x - 13 * 1, offset_y, 13, 23);
    m->ui.face = r_quad_pos_size(14 + 13 * 3 + offset_x, offset_y - 1, 26, 25);
}

static void
minesweeper_draw_frame(minesweeper_t *m, renderer_t *renderer)
{
    // draw frame
    r_push_quad_texture(renderer, m->frame.quads[0], m->frame.textures[0]);
    r_push_quad_texture(renderer, m->frame.quads[1], m->frame.textures[1]);
    r_push_quad_texture(renderer, m->frame.quads[2], m->frame.textures[2]);
    r_push_quad_texture(renderer, m->frame.quads[3], m->frame.textures[3]);
    r_push_quad_texture(renderer, m->frame.quads[4], m->frame.textures[4]);
    r_push_quad_texture(renderer, m->frame.quads[5], m->frame.textures[5]);
    r_push_quad_texture(renderer, m->frame.quads[6], m->frame.textures[6]);
    r_push_quad_texture(renderer, m->frame.quads[7], m->frame.textures[7]);
}

static void
minesweeper_draw_mines(minesweeper_t *m, renderer_t *renderer)
{
    for (int i = 0; i < MINEFIELD_WIDTH; i++) {
        for (int j = 0; j < MINEFIELD_HEIGHT; j++) {
            r_quad_t quad = r_quad_pos_size(
                                m->dims.border_px + m->dims.mine_px_width * i,
                                m->dims.top_bar_px_height + m->dims.mine_px_height * j,
                                m->dims.mine_px_width,
                                m->dims.mine_px_height);
            r_push_quad_texture(renderer, quad, tilemap_get_texcoords(m->minefield_state[i][j]));
        }
    }
}

static void
minesweeper_draw_status(minesweeper_t *m, renderer_t *renderer)
{
    r_push_quad_texture(renderer, m->ui.digit0, tilemap_get_texcoords(TILE_NUM_0));
    r_push_quad_texture(renderer, m->ui.digit1, tilemap_get_texcoords(TILE_NUM_0));
    r_push_quad_texture(renderer, m->ui.digit2, tilemap_get_texcoords(TILE_NUM_0));
    r_push_quad_texture(renderer, m->ui.digit3, tilemap_get_texcoords(TILE_NUM_0));
    r_push_quad_texture(renderer, m->ui.digit4, tilemap_get_texcoords(TILE_NUM_0));
    r_push_quad_texture(renderer, m->ui.digit5, tilemap_get_texcoords(TILE_NUM_0));
    r_push_quad_texture(renderer, m->ui.face, tilemap_get_texcoords(TILE_SMILE_HAPPY));
}
