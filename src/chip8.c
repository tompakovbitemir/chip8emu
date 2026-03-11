#include <stdio.h>
#include <string.h>

#include "bitya_utils.h"
#include "chip8.h"

// To pack these nicely and use these after that, some macros will be needed
static u8 fontset[80] = {
  0xf0, 0x90, 0x90, 0x90, 0xf0, // 0
  0x20, 0x60, 0x20, 0x20, 0x70, // 1
  0xf0, 0x10, 0xf0, 0x80, 0xf0, // 2
  0xf0, 0x10, 0xf0, 0x10, 0xf0, // 3
  0x90, 0x90, 0xf0, 0x10, 0x10, // 4
  0xf0, 0x80, 0xf0, 0x10, 0xf0, // 5
  0xf0, 0x80, 0xf0, 0x90, 0xf0, // 6
  0xf0, 0x10, 0x20, 0x40, 0x40, // 7
  0xf0, 0x90, 0xf0, 0x90, 0xf0, // 8
  0xf0, 0x90, 0xf0, 0x10, 0xf0, // 9
  0xf0, 0x90, 0xf0, 0x90, 0x90, // A
  0xe0, 0x90, 0xe0, 0x90, 0xe0, // B
  0xf0, 0x80, 0x80, 0x80, 0xf0, // C
  0xe0, 0x90, 0x90, 0x90, 0xe0, // D
  0xf0, 0x80, 0xf0, 0x80, 0xf0, // E
  0xf0, 0x80, 0xf0, 0x80, 0x80  // F
};

void chip8_init(Chip8Ctx *ctx)
{
  ctx->pc = 0x200;
  ctx->opcode = 0;
  ctx->I = 0;
  ctx->sp = 0;

  // Clear display, stack, registers, and memory
  memset((void*)ctx->gfx, 0, CHIP8_GFX_MEM_SIZE);
  memset((void*)ctx->stack, 0, 16*sizeof(*ctx->stack));
  memset((void*)ctx->V, 0, 16*sizeof(*ctx->V));
  memset((void*)ctx->memory, 0, CHIP8_MEM_SIZE*sizeof(*ctx->memory));
  // Load fontset
  int i;
  u8 *mem = ctx->memory;
  for (i = 0; i < 40; ++i) {
    mem[i] = fontset[i];
  }
  // Reset timers 
}

u8 chip8_stack_push(Chip8Ctx *ctx, u16 mem_location)
{
  if (ctx->sp >= 15) return 1;

  ctx->stack[ctx->sp++] = mem_location;
  return 0;
}

u16 chip8_stack_pop(Chip8Ctx *ctx)
{
  if (ctx->sp == 0) return 0;

  return ctx->stack[ctx->sp--];
}

void chip8_emulate_cycle(Chip8Ctx *ctx)
{
  // Fetch opcode
  ctx->opcode = (u16)ctx->memory[ctx->pc] << 8 | ctx->memory[ctx->pc + 1];
  // Decode opcode
  switch (ctx->opcode & 0xf000) {
  default:
    fprintf(stderr, "Unknown opcode: 0x%x\n", ctx->opcode);
    break;
  }

  // Update timers
  if (ctx->delay_timer > 0) --ctx->delay_timer;

  if (ctx->sound_timer > 0) {
    if (ctx->sound_timer == 1) {
      printf("BEEP!\n");
      --ctx->sound_timer;
    }
  }
}

EStatus chip8_load_program(Chip8Ctx *ctx, const char *fpath)
{
  FILE *program = fopen(fpath, "rb");

  i16 c = 0;
  u16 *pc = &ctx->pc;
  u16 i = 1;
  debug_log("Loading program:\n");
  for (; fread(&c, 2, 1, program); fread(&c, 2, 1, program)) {
    ctx->memory[*pc] = c & 0xff;
    ctx->memory[*pc+1] = c >> 8;
    debug_log("%02x %02x ", ctx->memory[*pc], ctx->memory[*pc+1]);
    if (i % 8 == 0) puts("");
    *pc += 2;
    i++;
  }
  puts("");

  fclose(program);
  *pc = 0x200;
  return OK;
}
