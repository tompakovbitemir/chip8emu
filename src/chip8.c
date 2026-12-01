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
  // Fetch opcode

  
  if (chip8_exec(ctx) == FAIL) debug_return(FAIL);

  // Update timers
  if (ctx->delay_timer > 0) --ctx->delay_timer;

  if (ctx->sound_timer > 0) {
    if (ctx->sound_timer == 1) {
      printf("BEEP!\n");
      --ctx->sound_timer;
    }
  }
  debug_return(OK);
}

EStatus chip8_exec(Chip8Ctx* ctx)
{
  u16 op = ctx->opcode = (u16)(ctx->mem[ctx->pc] << 8 | ctx->mem[ctx->pc + 1]);
  u8  n                = opcode & 0xf;
  u8  nn               = opcode & 0xff;
  u16 nnn              = opcode & 0xfff;
  u8  x                = (u8)((opcode & 0xf00) >> 8);
  u8  y                = (u8)((opcode & 0x0f0) >> 4);

  u8  *mem             = ctx->mem;
  u16 *pc              = ctx->pc;
  u8  *V               = ctx->V;
  u16 *I               = ctx->I;
  u8  *gfx             = ctx->gfx;
  u8  *draw_flag       = ctx->draw_flag;
  u8  *delay_timer     = ctx->delay_timer;
  u8  *sound_timer     = ctx->sound_timer;
  u8  *key             = ctx->key;
  u16 current_location = *pc;
  *pc += 2;

  switch (op >> 12) {
  case 0x0:
    if (op == 0x00e0) {
      memset((void*) ctx->gfx, 0, CHIP8_GFX_MEM_SIZE);
      draw_flag = 1;
    }
    if (op == 0x00ee) {
      if (chip8_stack_pop(ctx, &ctx->pc) == FAIL) debug_return(FAIL, "stack error");
    }
    break;
  case 0x1:
    pc = nnn;
    break;
  case 0x2:
    if (chip8_stack_push(ctx, current_location) == FAIL) debug_return(FAIL, "stack error");
    pc = nnn;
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
	mem[(*I + i) % CHIP8_MEM_SIZE] = v[i];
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
    fprintf(stderr, "Unknown opcode: 0x%x\n", opcode);
    debug_return(FAIL);
    break;
  }
  debug_return(FAIL);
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

/* Execute machine language subroutine at address NNN */
EStatus chip8_op_0nnn(Chip8Ctx *ctx)
{
  
  debug_return(FAIL);
}

/* Clear the screen */
EStatus chip8_op_00e0(Chip8Ctx *ctx)
{
  u16 i;
  for (i = 0; i < CHIP8_GFX_MEM_SIZE; ++i) {
    ctx->gfx[i] = 0;
  }

  ctx->draw_flag = 1;

  debug_return(OK);
}

/* Return from a subroutine */
EStatus chip8_op_00ee(Chip8Ctx *ctx)
{
  u16 result;
  if (chip8_stack_pop(ctx, &result) != OK) {
    fprintf(stderr, "(chip8_op_00ee) Error: stack is empty\n");
    debug_return(FAIL);
  }
  debug_return(OK);
}

/* Jump to address NNN */
EStatus chip8_op_1nnn(Chip8Ctx *ctx)
{
  u16 addr = ctx->opcode & 0xfff;
  if (addr > 0xfff) {
    fprintf(stderr,
	    "(chip8_op_1nnn) FATAL: tried to jump to address 0x%x.\n", addr);
    debug_return(FAIL);
  }
  debug_return(OK);
}

/* Execute subroutine starting at address NNN */
EStatus chip8_op_2nnn(Chip8Ctx *ctx)
{
  if (chip8_stack_push(ctx, ctx->pc) == FAIL) return FAIL;
  ctx->pc = ctx->opcode & 0xfff;
  debug_return(OK);
}

/* Skip the following instruction if the value of register VX equals NN */
EStatus chip8_op_3xnn(Chip8Ctx *ctx)
{
  if (ctx->V[ctx->opcode & 0xf00 >> 8] == (ctx->opcode & 0xff)) {
    ctx->pc += 2;
  }
  debug_return(OK);
}

/* Skip the following instruction if the value of register VX is not equal to NN */
EStatus chip8_op_4xnn(Chip8Ctx *ctx)
{
  if (ctx->V[ctx->opcode & 0xf00 >> 8] != (ctx->opcode & 0xff)) {
    ctx->pc += 2;
  }
  debug_return(OK);
}

/* Skip the following instruction if the value of register VX is equal to the value of register VY  */
EStatus chip8_op_5xy0(Chip8Ctx *ctx)
{
  if (ctx->V[ctx->opcode & 0xf00 >> 8] == ctx->V[ctx->opcode & 0xf0 >> 4]) {
    ctx->pc += 2;
  }
  return OK;
}

/* Store number NN in register VX */
EStatus chip8_op_6xnn(Chip8Ctx *ctx)
{
  ctx->V[ctx->opcode & 0xf00 >> 8] = ctx->opcode & 0xff;
  return OK;
}

/* Add the value NN to register VX */
EStatus chip8_op_7xnn(Chip8Ctx *ctx)
{
  ctx->V[ctx->opcode & 0xf00 >> 8] += ctx->opcode & 0xff;
  return OK;
}

/* Store the value of register VY in register VX */
EStatus chip8_op_8xy0(Chip8Ctx *ctx)
{
  ctx->V[ctx->opcode & 0xf00 >> 8] = ctx->V[ctx->opcode & 0xf0 >> 4];
  return OK;
}

/* Set VX to VX | VY */
EStatus chip8_op_8xy1(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  *x |= *y;

  return OK;
}

/* Set VX to VX & VY */
EStatus chip8_op_8xy2(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  *x &= *y;

  return OK;
}

/* Set VX to VX ^ VY */
EStatus chip8_op_8xy3(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  *x ^= *y;

  return OK;
}

/* Add the value of register VY to register VX
   Set VF to 1 if a carry occurs, to 0 otherwise */
EStatus chip8_op_8xy4(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  u8 *Vf = &ctx->V[0xf];
  if ((u16)*x + (u16)*y > 255) {
    *Vf = 1;
  } else {
    *Vf = 0;
  }

  *x += *y;

  return OK;
}

/* Subtract the value of register VY from register VX
   Set VF to 0 if a borrow occurs, to 1 otherwise */
EStatus chip8_op_8xy5(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  u8 *Vf = &ctx->V[0xf];
  if ((i16)*x - (i16)*y < 0) {
    *Vf = 1;
  } else {
    *Vf = 0;
  }

  *x -= *y;

  return OK;
}

/* Store the value of register VY shifted right one bit in register VX
   Set register VF to the least significant bit prior to the shift
   VY is unchanged */
EStatus chip8_op_8xy6(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  u8 *Vf = &ctx->V[0xf];

  *Vf = *y & 1;
  *x = *y >> 1;

  return OK;
}

/* Set register VX to the value of VY minus VX
   Set VF to 00 if a borrow occurs
   Set VF to 01 if a borrow does not occur */
EStatus chip8_op_8xy7(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  u8 *Vf = &ctx->V[0xf];

  if ((i16)*y - (i16)*x < 0) {
    *Vf = 1;
  } else {
    *Vf = 0;
  }

  *x = *y - *x;

  return OK;
}

/* Store the value of register VY shifted left one bit in register VX
   Set register VF to the most significant bit prior to the shift
   VY is unchanged */
EStatus chip8_op_8xye(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];
  u8 *Vf = &ctx->V[0xf];

  *Vf = *y & 0x80;
  *x = *y << 1;

  return OK;
}

/* Skip the following instruction if the value of register VX is not equal to
   the value of register VY */
EStatus chip8_op_9xy0(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];

  if (*x != *y) {
    ctx->pc += 2;
  }

  return OK;
}

/* Store memory address NNN in register I */
EStatus chip8_op_annn(Chip8Ctx *ctx)
{
  ctx->I = ctx->opcode & 0xfff;
  return OK;
}

/* Jump to address NNN + V0 */
EStatus chip8_op_bnnn(Chip8Ctx *ctx)
{
  ctx->pc = ctx->V[0] + ctx->opcode & 0xfff;
  
  return OK;
}

/* Set VX to a random number with a mask of NN */
EStatus chip8_op_cxnn(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  *x = random() % (ctx->opcode & 0xff);
  return OK;
}

/* Draw a sprite at position VX, VY with N bytes of sprite data starting at the address stored in I
   Set VF to 01 if any set pixels are changed to unset, and 00 otherwise */
EStatus chip8_op_dxyn(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *y = &ctx->V[ctx->opcode & 0xf0 >> 4];

  return FAIL;
}

/* Skip the following instruction if the key corresponding to the hex value currently stored in register VX is pressed */
EStatus chip8_op_ex9e(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];

  return FAIL;
}

/* Skip the following instruction if the key corresponding to the hex value currently stored in register VX is not pressed */
EStatus chip8_op_exa1(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];

  return FAIL;
}

/* Store the current value of the delay timer in register VX */
EStatus chip8_op_fx07(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  *x = ctx->delay_timer;
}

/* Wait for a keypress and store the result in register VX */
EStatus chip8_op_fx0a(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];

  return FAIL;
}

/* Set the delay timer to the value of register VX */
EStatus chip8_op_fx15(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  ctx->delay_timer = *x;
  return OK;
}

/* Set the sound timer to the value of register VX */
EStatus chip8_op_fx18(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  ctx->sound_timer = *x;
  return OK;
}

/* Add the value stored in register VX to register I */
EStatus chip8_op_fx1e(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  ctx->I += *x;
  return OK;
}

/* Set I to the memory address of the sprite data corresponding to the hexadecimal digit stored in register VX */
EStatus chip8_op_fx29(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];

  return FAIL;
}

/* Store the binary-coded decimal equivalent of the value stored in register VX at addresses I, I + 1, and I + 2 */
EStatus chip8_op_fx33(Chip8Ctx *ctx)
{
  u8 *x = &ctx->V[ctx->opcode & 0xf00 >> 8];
  u8 *addr = ctx->mem;
  addr[ctx->I] = *x / 100;
  addr[ctx->I+1] = *x / 10 % 10;
  addr[ctx->I+2] = *x % 100;
  return OK;
}

/* Store the values of registers V0 to VX inclusive in memory starting at address I
   I is set to I + X + 1 after operation */
EStatus chip8_op_fx55(Chip8Ctx *ctx)
{
  u8 xi = ctx->opcode & 0xf00 >> 8;
  u8 *addr = ctx->mem;
  u16 *I = &ctx->I;

  for (u8 i = 0; i < xi; ++i) {
    addr[*I+i] = ctx->V[i];
  }
  *I += xi + 1;

  return OK;
}

/* Fill registers V0 to VX inclusive with the values stored in memory starting at address I
   I is set to I + X + 1 after operation */
EStatus chip8_op_fx65(Chip8Ctx *ctx)
{
  u8 xi = ctx->opcode & 0xf00 >> 8;
  u8 *addr = ctx->mem;
  u16 *I = &ctx->I;

  for (u8 i = 0; i < xi; ++i) {
    ctx->V[i] = addr[*I+i];
  }
  *I += xi + 1;

  return OK;
}

void chip8_test_opcodes()
{
  /* Create a test Chip8Ctx struct
     For each opcode, check if it produces desirable result
   */
  Chip8Ctx ctx;
  chip8_init(&ctx);
  
}
