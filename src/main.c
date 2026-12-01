#include <SDL3/SDL_init.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "SDL3/SDL.h"
#include "SDL3/SDL_main.h"
#include "chip8.h"

#define FRAME_TIME_MS 1000./60. // target time
#define PIXEL_SZ 15
#define SCR_WIDTH PIXEL_SZ*64
#define SCR_HEIGHT PIXEL_SZ*32

typedef struct {
  SDL_Window *window;
  SDL_Renderer *renderer;
  Chip8Ctx *c8ctx;
  u64 prev_frame;
  u8 quit;
  SDL_Event e;
} AppState;

int main(i32 argc, u8 **argv)
{
  // INIT
  if (!SDL_Init(SDL_INIT_VIDEO)) {
    return SDL_APP_FAILURE;
  }

  AppState *as = (AppState *)SDL_calloc(1, sizeof(AppState));
  as->window = SDL_CreateWindow("CHIP-8 Emulator by Tompakov Bitemir", SCR_WIDTH, SCR_HEIGHT, 0);
  as->renderer = SDL_CreateRenderer(as->window, "opengl");
  as->c8ctx = &(Chip8Ctx){0};
  chip8_print_ctx(as->c8ctx);
  chip8_init(as->c8ctx);
  chip8_print_ctx(as->c8ctx);
  as->prev_frame = SDL_GetTicks();

  if (argc > 1) {
    if (chip8_load_program(as->c8ctx, argv[1]) != OK) {
      eprintf("Couldn't load program\n");
      return 1;
    }
  }

  srandom(time(NULL));

  SDL_Renderer *rend = (SDL_Renderer *) as->renderer;
  Chip8Ctx *ctx = as->c8ctx;
  chip8_print_ctx(as->c8ctx);
  const u64 now = SDL_GetTicks();
  SDL_FRect rect = {0};
  rect.w = PIXEL_SZ;
  rect.h = PIXEL_SZ;
  size_t i, j;

  SDL_SetRenderDrawColor(rend, 0, 0, 0, 0xff);
  SDL_RenderClear(rend);
  while (!as->quit) {
    while (SDL_PollEvent(&as->e)) {
      switch (as->e.type) {
      case SDL_EVENT_QUIT:
	as->quit = 1;
      case SDL_EVENT_KEY_DOWN:
	if (as->e.key.scancode == SDL_SCANCODE_ESCAPE) {
	  as->quit = 1;
	}
      }
    }
    while ((now - as->prev_frame) >= FRAME_TIME_MS) {
      chip8_cycle(ctx);
      as->prev_frame += FRAME_TIME_MS;
    }
    if (ctx->draw_flag) {
      SDL_SetRenderDrawColor(rend, 0, 0, 0, 0xff);
      SDL_RenderClear(rend);
      SDL_SetRenderDrawColor(rend, 0xdd, 0xdd, 0xdd, 0xff);
      for (i = 0; i < 32; ++i) {
	for (j = 0; j < 64; ++j) {
	  if (ctx->gfx[i*64 + j]) {
	    rect.x = j*PIXEL_SZ;
	    rect.y = i*PIXEL_SZ;
	    SDL_RenderFillRect(rend, &rect);
	  }
	}
      }
      ctx->draw_flag = 0;
    }
    SDL_RenderPresent(rend);
  }

  if (as != NULL) {
    SDL_DestroyRenderer(as->renderer);
    SDL_DestroyWindow(as->window);
    SDL_free(as);
  }
}
