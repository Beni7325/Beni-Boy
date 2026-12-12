#ifndef GB_H
#define GB_H

#include "cpu.h"
#include "memory.h"
#include "timer.h"
#include "ppu.h"
#include "cartridge.h"

typedef enum {
    UP=0, DOWN, LEFT, RIGHT, A, B, START, SELECT
} Type_Keys;

typedef struct GB {
    LR35902 cpu;
    Memory mem;
    Timer timer;
    PPU ppu;
    Cartridge cart;
    uint8_t joypad_reg;
    uint8_t keys[8];
} GB;

void execute_cpu_cycle(GB *gb);

#endif /* GB_H */
