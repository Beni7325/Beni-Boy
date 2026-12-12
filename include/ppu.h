#ifndef PPU_H
#define PPU_H

#include <stdint.h>

typedef struct GB GB;

#define WIDTH 160
#define HEIGHT 144


typedef enum {
    HBLANK = 0,
    VBLANK = 1,
    OAM_SEARCH = 2,
    DATA_TRANSFER = 3,
    OAM_BUG = 4
} PPU_State;

typedef struct {
    uint8_t y;
    uint8_t x;
    uint8_t tile_no;
    uint8_t attributes;
} Sprite_Data;

typedef struct {

    PPU_State state;

    uint32_t *screen;
    uint32_t *lcd;
    uint8_t curr_pxl;
    uint16_t ticks;

    uint8_t lcdc;
    uint8_t stat;

    uint8_t scy;
    uint8_t scx;
    uint8_t ly;
    uint8_t lyc;
    uint8_t wy;
    uint8_t wx;

    uint8_t bgp;
    uint8_t obp0;
    uint8_t obp1;

    uint8_t stat_cond_met;
    uint8_t window_line_counter;
    uint8_t screen_off;


    // Array that contains the data of the 10 sprites in the current scanline.
    Sprite_Data *sprites;
    // Number of sprites in the current scanline (Maximum of 10)
    uint8_t sprites_in_scanline;

} PPU;


void init_ppu(PPU *ppu);

void free_ppu(PPU *ppu);

void tick_ppu(GB *gb);

#endif /* PPU_H */
