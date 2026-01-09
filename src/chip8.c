#include <stdio.h>

#include "bitya_utils.h"
#include "chip8.h"

void chip8_init(Chip8Ctx *ctx)
{
  ctx->pc = 0x200;
  ctx->opcode = 0;
  ctx->I = 0;
  ctx->sp = 0;

  // Clear display
  // Clear stack
  // Clear registers
  // Clear memory

  // Load fontset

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
  // Decode opcode
  // Execute opcode

  // Update timers
}
