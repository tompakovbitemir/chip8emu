#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

void chip8_print_ctx(Chip8Ctx *ctx)
{
  printf("op: %d pc: %d I: %d\n", ctx->opcode, ctx->pc, ctx->I);
}

EStatus chip8_init(Chip8Ctx *ctx)
{
  ctx->pc = 0x200;
  ctx->opcode = 0;
  ctx->I = 0;
  ctx->sp = 0;

  // Clear display, stack, registers, and memory
  memset((void*)ctx->gfx, 0, CHIP8_GFX_MEM_SIZE);
  memset((void*)ctx->stack, 0, 16*sizeof(*ctx->stack));
  memset((void*)ctx->V, 0, 16*sizeof(*ctx->V));
  memset((void*)ctx->mem, 0, CHIP8_MEM_SIZE*sizeof(*ctx->mem));
  // Load fontset
  int i;
  for (i = 0x50; i < 0x50 + 40; ++i) {
    ctx->mem[i] = fontset[i];
  }
  // Reset timers
  ctx->delay_timer = 0;
  ctx->sound_timer = 0;
}

EStatus chip8_stack_push(Chip8Ctx *ctx, u16 mem_location)
{
  if (ctx->sp >= 15) debug_return(FAIL, "stack overflow");

  ctx->stack[ctx->sp++] = mem_location;
  debug_return(OK);
}

EStatus chip8_stack_pop(Chip8Ctx *ctx, u16 *to)
{
  if (ctx->sp == 0) debug_return(FAIL, "empty stack");

  *to = ctx->stack[ctx->sp--];
  debug_return(OK);
}

EStatus chip8_cycle(Chip8Ctx *ctx)
{
  if (chip8_exec(ctx) == FAIL) debug_return(FAIL);

  // Update timers
  if (ctx->delay_timer > 0) --ctx->delay_timer;

  if (ctx->sound_timer > 0) {
    if (ctx->sound_timer > 1) {
      printf("BEEP!\n");
      --ctx->sound_timer;
    }
  }
  debug_return(OK);
}

EStatus chip8_exec(Chip8Ctx* ctx)
{
  u16 op = ctx->opcode = (u16)(ctx->mem[ctx->pc] << 8 | ctx->mem[ctx->pc + 1]);
  u8  n                = op & 0xf;
  u8  nn               = op & 0xff;
  u16 nnn              = op & 0xfff;
  u8  x                = (u8)((op & 0xf00) >> 8);
  u8  y                = (u8)((op & 0x0f0) >> 4);

  u8  *mem             = ctx->mem;
  u16 *pc              = &ctx->pc;
  u8  *V               = ctx->V;
  u16 *I               = &ctx->I;
  u8  *gfx             = ctx->gfx;
  u8  *draw_flag       = &ctx->draw_flag;
  u8  *delay_timer     = &ctx->delay_timer;
  u8  *sound_timer     = &ctx->sound_timer;
  u8  *key             = ctx->key;
  u16 current_location = *pc;
  *pc += 2;

  switch (op >> 12) {
  case 0x0:
    if (op == 0x00e0) {
      memset((void*) ctx->gfx, 0, CHIP8_GFX_MEM_SIZE);
      *draw_flag = 1;
    }
    if (op == 0x00ee) {
      if (chip8_stack_pop(ctx, &ctx->pc) == FAIL) debug_return(FAIL, "stack error");
    }
    break;
  case 0x1:
    *pc = nnn;
    break;
  case 0x2:
    if (chip8_stack_push(ctx, current_location) == FAIL) debug_return(FAIL, "stack error");
    *pc = nnn;
    break;
  case 0x3:
    if (V[x] == nn) pc += 2;
    break;
  case 0x4:
    if (V[x] != nn) pc += 2;
    break;
  case 0x5:
    if ((op & 0x0) == op) {
      if (V[x] == V[y]) pc += 2;
    } else debug_return(FAIL, "unknown opcode");
    break;
  case 0x6:
    V[x] = nn;
    break;
  case 0x7:
    V[x] += nn;
    break;
  case 0x8:
    switch (op & 0xf) {
    case 0x0:
      V[x] = V[y];
      break;
    case 0x1:
      V[x] |= V[y];
      break;
    case 0x2:
      V[x] &= V[y];
      break;
    case 0x3:
      V[x] ^= V[y];
      break;
    case 0x4:
      if (0xff - V[x] < V[y])
	V[0xf] = 1;
      else
	V[0xf] = 0;
      V[x] += V[y];
      break;
    case 0x5:
      if (V[x] < V[y])
	V[0xf] = 0;
      else
	V[0xf] = 1;
      V[x] -= V[y];
      break;
    case 0x6:
      V[0xf] = V[x] & 0x1;
      V[x] >>= V[y];
      break;
    case 0x7:
      if (V[y] < V[x])
	V[0xf] = 0;
      else
	V[0xf] = 1;
      V[y] -= V[x];
      break;
    case 0xe:
      V[0xf] = V[x] & 0x80;
      break;
    }
    break;
  case 0x9:
    if (op & 0x0 == op) {
      if (V[x] != V[y]) *pc += 2;
    }
    else debug_return(FAIL, "unknown opcode");
    break;
  case 0xa:
    *I = nnn;
    break;
  case 0xb:
    *pc = (nnn + V[0]) % CHIP8_MEM_SIZE;
    break;
  case 0xc:
    V[x] = random() & nn;
    break;
  case 0xd: //TODO
    break;
  case 0xe:
    if (op & 0xff == 0x9e) {
      if (key[x]) *pc += 2;
    }
    else if (op & 0xff == 0xa1) {
      if (!key[x]) *pc += 2;
    }
    break;
  case 0xf:
    switch (op & 0xff) {
    case 0x07:
      V[x] = *delay_timer;
      break;
    case 0x0a: // TODO
      break;
    case 0x15:
      *delay_timer = V[x];
      break;
    case 0x18:
      *sound_timer = V[x];
      break;
    case 0x1e:
      *I += V[x];
      break;
    case 0x29: // TODO
      break;
    case 0x33: // TODO
      break;
    case 0x55:
      for (int i = 0; i < x; i++) {
	mem[(*I + i) % CHIP8_MEM_SIZE] = V[i];
      }
      break;
    case 0x65:
      for (int i = 0; i < x; i++) {
	V[i] = mem[(*I + i) % CHIP8_MEM_SIZE];
      }
      break;
    }
    break;
  default:
    fprintf(stderr, "Unknown opcode: 0x%x\n", op);
    debug_return(FAIL);
    break;
  }
  debug_return(OK);
}

EStatus chip8_load_program(Chip8Ctx *ctx, const char *fpath)
{
  FILE *program = fopen(fpath, "rb");

  i16 c = 0;
  u16 *pc = &ctx->pc;
  debug_log("Loading program:\n");
  // TODO: load the whole file into a buffer, then memset */
  for (u16 i = 1; fread(&c, 2, 1, program); fread(&c, 2, 1, program), i++) {
    ctx->mem[*pc] = c & 0xff;
    ctx->mem[*pc+1] = c >> 8;
    debug_log("%02x %02x ", ctx->mem[*pc], ctx->mem[*pc+1]);
    if (i % 8 == 0) puts("");
    *pc += 2;
    i++;
  }
  puts("");

  fclose(program);
  *pc = 0x200;
  debug_return(OK);
}
