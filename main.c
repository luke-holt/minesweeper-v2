#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>

#include <SDL3/SDL.h>

#include "glad/glad.h"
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
        r_rect_t rects[8];
        r_quad_t texs[8];
    } frame;

    r_quad_t tile_tex;

} minesweeper_t;
static void minesweeper_init(minesweeper_t *minesweeper, int tiles_x, int tiles_y);
static void minesweeper_draw(minesweeper_t *minesweeper, render_t *renderer);

typedef struct {
    int width;
    int height;
    SDL_Window *window;
    SDL_GLContext gl_context;
} window_t;
static void window_init(window_t *window, int width, int height, const char *name);

static inline bool should_quit(void);

typedef struct {
    render_t renderer;
    window_t window;
} app_state_t;
static app_state_t app = {0};

int
main(void)
{
    minesweeper_t minesweeper;

    minesweeper_init(&minesweeper, 69, 69);
    window_init(&app.window, minesweeper.dims.window_width_px, minesweeper.dims.window_height_px, "Minesweeper");
    r_init(&app.renderer, minesweeper.dims.window_width_px, minesweeper.dims.window_height_px);
    app.renderer.clear_color = COLOR(1.0f, 0.16f, 0.19f, 0.39f);
    r_load_texture_png(&app.renderer, "src/tilemap.png");

    // main loop

    pc_t frame_pc;

    while (!should_quit()) {

        // start of frame
        pc_tick(&frame_pc);

        minesweeper_draw(&minesweeper, &app.renderer);

        r_draw(&app.renderer);

        // present frame
        SDL_GL_SwapWindow(app.window.window);

        // end of frame
        pc_tick(&frame_pc);

        int frame_time = (1000 / 15);
        int actual = (frame_pc.end - frame_pc.start);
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

    ok = gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress);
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

    m->frame.texs[0] = tilemap_get_texcoords(TILE_FRAME_TOP_LEFT);
    m->frame.texs[1] = tilemap_get_texcoords(TILE_FRAME_TOP_MID);
    m->frame.texs[2] = tilemap_get_texcoords(TILE_FRAME_TOP_RIGHT);
    m->frame.texs[3] = tilemap_get_texcoords(TILE_FRAME_BOT_LEFT);
    m->frame.texs[4] = tilemap_get_texcoords(TILE_FRAME_BOT_MID);
    m->frame.texs[5] = tilemap_get_texcoords(TILE_FRAME_BOT_RIGHT);
    m->frame.texs[6] = tilemap_get_texcoords(TILE_FRAME_SIDE_LEFT);
    m->frame.texs[7] = tilemap_get_texcoords(TILE_FRAME_SIDE_RIGHT);

    m->frame.rects[0] = (r_rect_t) { 0, 0, border_px, top_bar_px_height };
    m->frame.rects[1] = (r_rect_t) { border_px, 0, scw - border_px, top_bar_px_height };
    m->frame.rects[2] = (r_rect_t) { scw - border_px, 0, scw, top_bar_px_height };

    m->frame.rects[3] = (r_rect_t) { 0, sch - border_px, border_px, sch };
    m->frame.rects[4] = (r_rect_t) { border_px, sch - border_px, scw - border_px, sch };
    m->frame.rects[5] = (r_rect_t) { scw - border_px, sch - border_px, scw, sch };

    m->frame.rects[6] = (r_rect_t) { 0, top_bar_px_height, border_px, sch - border_px };
    m->frame.rects[7] = (r_rect_t) { scw - border_px, top_bar_px_height, scw, sch - border_px };
}

static void
minesweeper_draw(minesweeper_t *m, render_t *renderer)
{
    // draw frame
    r_push_rect_texture(renderer, m->frame.rects[0], m->frame.texs[0]);
    r_push_rect_texture(renderer, m->frame.rects[1], m->frame.texs[1]);
    r_push_rect_texture(renderer, m->frame.rects[2], m->frame.texs[2]);
    r_push_rect_texture(renderer, m->frame.rects[3], m->frame.texs[3]);
    r_push_rect_texture(renderer, m->frame.rects[4], m->frame.texs[4]);
    r_push_rect_texture(renderer, m->frame.rects[5], m->frame.texs[5]);
    r_push_rect_texture(renderer, m->frame.rects[6], m->frame.texs[6]);
    r_push_rect_texture(renderer, m->frame.rects[7], m->frame.texs[7]);

    // draw tiles
}
