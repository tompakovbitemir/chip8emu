#pragma once

#include <stdio.h>
#include <stdint.h>

#define eprintf(...) fprintf(stderr, __VA_ARGS__)

#ifdef DEBUG
#define debug_log(...) printf(__VA_ARGS__)
#define debug_err(...) eprintf(__VA_ARGS__)
#define debug_return(x, err...)						\
  do {									\
    if ((x) == FAIL) {							\
      eprintf("(!!) %s : %s @ line %d. " err "\n", __FILE__, __func__, __LINE__); \
    }									\
    return (x);								\
  } while(0)
typedef enum Status {
  OK,
  FAIL,
} EStatus;
#else
#define debug_log(...)
#define debug_return(x)
#define EStatus void
#endif

// Long live explicit type sizes!
typedef int8_t i8;
typedef uint8_t u8;
typedef int16_t i16;
typedef uint16_t u16;
typedef int32_t i32;
typedef uint32_t u32;
typedef int64_t i64;
typedef uint64_t u64;

typedef float f32;
typedef double f64;

#define CHIP8_MEM_SIZE 4096
#define CHIP8_GFX_MEM_SIZE 256 // 8 1-bit pixels per byte, 64x32
#define CHIP8_GFX_TOTAL_PIXELS 2048 // 64x32 screen

/* The CHIP-8 context struct.

   The system memory map:
   0x000-0x1FF - Chip 8 interpreter (contains font set in emu). May even remove
                 this as modern machines have more than enough memory to hold
                 the interpreter separately.
   0x050-0x0A0 - Used for the built in 4x5 pixel font set (0-F). I think this
                 should be reduced to 0x050-0x078 with byte packing to allow
                 more memory for chip 8 interpreter, although this may not be
                 needed and will only increase complexity of code. Or the packed
		 bytes could actually contain more data, not only [0-9][A-F]
   0x200-0xFFF - Program ROM and work RAM
*/

typedef struct Chip8Ctx {
  /* There are 35 opcodes, two bytes long each
     TODO: isn't it basically pc? */
  u16 opcode;
  u8 mem[CHIP8_MEM_SIZE];
  /* 16 registers V0 through VE, the 16th being the carry flag*/
  u8 V[16];
  /* Index register and program counter */
  u16 I;
  u16 pc;
  /* 2048 pixels in a 64x32 screen */
  u8 gfx[64 * 32 / 8];
  u8 draw_flag;

  u8 delay_timer;
  u8 sound_timer;

  u16 stack[16];
  u8 sp;

  u8 key[16];
} Chip8Ctx;

typedef enum Opcodes {
  x00E0, x00EE, x1NNN, x2NNN, x3XNN, x4XNN, x5XY0, x6XNN, x7XNN, x8XY0, x8XY1,
  x8XY2, x8XY3, x8XY4, x8XY5, x8XY6, x8XY7, x8XYE, x9XY0, xANNN, xBNNN, xCXNN,
  xDXYN, xEX9E, xEXA1, xFX07, xFX0A, xFX15, xFX18, xFX1E, xFX29, xFX33, xFX55,
  xFX65, BAD_OPCODE
} EOpcode;

#define C8C Chip8Ctx
void chip8_print_ctx(C8C *ctx);
EStatus chip8_init(C8C *ctx);
EStatus chip8_stack_push(C8C *ctx, u16 mem_location);
EStatus chip8_stack_pop(C8C *ctx, u16 *to);
EStatus chip8_cycle(C8C *ctx);
EStatus chip8_exec(EOpcode op);
EStatus chip8_load_program(C8C *ctx, const char *fpath);
#undef C8C

