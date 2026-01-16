#include <SDL3/SDL_init.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <stdio.h>

#define SDL_MAIN_USE_CALLBACKS 1
#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"
#include "bitya_utils.h"
#include "chip8.h"

#define FRAME_TIME_IN_MS 250 // target time
#define PIXEL_SZ 20
#define SCR_WIDTH PIXEL_SZ*64
#define SCR_HEIGHT PIXEL_SZ*32

typedef struct {
  SDL_Window *window;
  SDL_Renderer *renderer;
  Chip8Ctx *c8ctx;
  u64 prev_frame;
} AppState;

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    return SDL_APP_FAILURE;
  }

  AppState *as = (AppState *)SDL_calloc(1, sizeof(AppState));
  as->window = SDL_CreateWindow("CHIP-8 Emulator by bitya", SCR_WIDTH, SCR_HEIGHT, 0);
  as->renderer = SDL_CreateRenderer(as->window, "opengl");
  as->c8ctx = &(Chip8Ctx){0};
  chip8_init(as->c8ctx);
  as->prev_frame = SDL_GetTicks();

  if (argc > 1) {
    if (chip8_load_program(as->c8ctx, argv[1]) != OK) {
      return SDL_APP_FAILURE;
    }
  }


  *appstate = as;

  const int vCompiled = SDL_VERSION;
  const int vLinked = SDL_GetVersion();

  debug_log("SDL compiled version: %d.%d.%d\n"
	    "SDL linked version:   %d.%d.%d\n",
	    SDL_VERSIONNUM_MAJOR(vCompiled), SDL_VERSIONNUM_MINOR(vCompiled), SDL_VERSIONNUM_MICRO(vCompiled),
	    SDL_VERSIONNUM_MAJOR(vLinked),   SDL_VERSIONNUM_MINOR(vLinked),   SDL_VERSIONNUM_MICRO(vLinked));

  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
  AppState *as = (AppState *)appstate;
  SDL_Renderer *rend = (SDL_Renderer *) as->renderer;
  Chip8Ctx *ctx = as->c8ctx;
  const u64 now = SDL_GetTicks();
  SDL_FRect rect = {0};
  rect.w = PIXEL_SZ;
  rect.h = PIXEL_SZ;
  size_t i, j;

  while ((now - as->prev_frame) >= FRAME_TIME_IN_MS) {
    // update logic
    // I'd guess that emulate_cycle() goes in here
    as->prev_frame += FRAME_TIME_IN_MS;
  }
  if (1) { // if draw flag is set then draw screen and reset flag
    SDL_SetRenderDrawColor(rend, 0, 0, 0, 0xff);
    SDL_RenderClear(rend);
    SDL_SetRenderDrawColor(rend, 0xdd, 0xdd, 0xdd, 0xff);
    for (i = 0; i < 32; ++i) {
      for (j = 0; j < 64; ++j) {
	// TODO: put actual condition instead of checking rendering capabilities
	// if (ctx->gfx[i*64 + j]) {
	if ((i % 2 == 0 && j % 2 == 1) ||
	    (i % 2 == 1 && j % 2 == 0)) { 
	  rect.x = j*PIXEL_SZ;
	  rect.y = i*PIXEL_SZ;
	  SDL_RenderFillRect(rend, &rect);
	}
      }
    }
  }
  SDL_RenderPresent(rend);
  return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
  switch (event->type) {
  case SDL_EVENT_QUIT:
    return SDL_APP_SUCCESS;
  default:
    return SDL_APP_CONTINUE;
    break;
  }
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
  AppState *as = (AppState*)appstate;
  if (appstate != NULL) {
    SDL_DestroyRenderer(as->renderer);
    SDL_DestroyWindow(as->window);
    SDL_free(as);
  }
}
