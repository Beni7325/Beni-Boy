#include "memory.h"
#include "gb.h"
#include "ppu.h"
#include "interrupts.h"
#include "cartridge.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define DIV 0xFF04
#define TIMA 0xFF05
#define TMA 0xFF06
#define TAC 0xFF07


/*uint8_t *rom = NULL;
uint32_t rom_size; // In KB

uint8_t *rom_bank_00 = NULL;        // 0x0000 - 0x3FFF
uint8_t *rom_bank_01__NN = NULL;    // 0x4000 - 0x7FFF

uint8_t vram[0x2000];               // 0x8000 - 0x9FFF

uint8_t external_ram[0x2000];       // 0xA000 - 0xBFFF

uint8_t wram_0[0x1000];             // 0xC000 - 0xCFFF
uint8_t wram_1[0x1000];             // 0xD000 - 0xDFFF
uint8_t echo[0x1E00];               // 0xE000 - 0xFDFF

uint8_t oam[0xA0];                  // 0xFE00 - 0xFE9F

uint8_t nu[0x60];                   // 0xFEA0 - 0xFEFF

uint8_t io[0x80];                   // 0xFF00 - 0xFF7F

uint8_t hram[0x7F];                 // 0xFF80 - 0xFFFE

uint8_t interr_enable_reg;          // 0xFFFF*/

void init_mem(Memory *mem) {

    mem->vram         = (uint8_t*)calloc(0x2000, sizeof(uint8_t));
    //mem->external_ram = (uint8_t*)calloc(0x2000, sizeof(uint8_t));
    mem->wram_0       = (uint8_t*)calloc(0x1000, sizeof(uint8_t));
    mem->wram_1       = (uint8_t*)calloc(0x1000, sizeof(uint8_t));
    mem->echo         = (uint8_t*)calloc(0x1E00, sizeof(uint8_t));
    mem->oam          = (uint8_t*)calloc(0x00A0, sizeof(uint8_t));
    mem->nu           = (uint8_t*)calloc(0x0060, sizeof(uint8_t));
    mem->io           = (uint8_t*)calloc(0x0080, sizeof(uint8_t));
    mem->hram         = (uint8_t*)calloc(0x007F, sizeof(uint8_t));

    for (int i=0; i<0x80; ++i) {
        mem->io[i] = 0xFF;
    }

    mem->interr_enable_reg = 0x00;

    /*// Setup Audio
    write_byte(mem, 0xFF26, 0x80);
    write_byte(mem, 0xFF11, 0x80);
    write_byte(mem, 0xFF12, 0xF3);
    write_byte(mem, 0xFF25, 0xF3);
    write_byte(mem, 0xFF24, 0x77);

    // Setup BG Palette
    write_byte(mem, 0xFF47, 0xFC);
*/
}

/*int load_rom(Memory *mem, char *rom_name) {

    struct stat s;
    int status;

    int fd = open(rom_name, O_RDONLY);
    if (fd < 0) {
        perror("Error opening the rom");
        return 1;
    }

    if (fstat(fd, &s) == -1) {
        perror("Error measuring the rom's size");
        return 1;
    }
    mem->rom_size = s.st_size;
    mem->rom = mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (mem->rom == MAP_FAILED) {
        perror("Error loading the ROM into memory");
        return 1;
    }
    close(fd);

    printf("\"%s\" (%ldKB) was loaded correctly\n", rom_name, s.st_size >> 10);


    mem->interr_enable_reg = 0x00;

    // Temp until I implement MBC's
    mem->rom_bank_00 = &(mem->rom[0x0]);
    mem->rom_bank_01__NN = &(mem->rom[0x4000]);

    return 0;
}*/

void free_mem(Memory *mem) {

    

    free(mem->vram);
    //free(mem->external_ram);
    free(mem->wram_0);
    free(mem->wram_1);
    free(mem->echo);
    free(mem->oam);
    free(mem->nu);
    free(mem->io);
    free(mem->hram);

}

/**
 +  Function that returns a pointer of the memory with the corresponding high nibble (From 0x00 to 0xF1)
 *  Its used *ONLY* to get a src pointer for memcpy for a DMA transfer
 */
uint8_t *get_ptr_at_high_nibble(GB *gb, uint8_t high_addr_nibble) {

    if (high_addr_nibble > 0xF1) return NULL;

    switch ( (high_addr_nibble >> 4) ) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x3:
            return gb->cart.rom_bank_00 + (high_addr_nibble);
        case 0x4:
        case 0x5:
        case 0x6:
        case 0x7:
            return gb->cart.rom_bank_01__NN + ((high_addr_nibble << 8) - 0x4000);
        case 0x8:
        case 0x9:
            return gb->mem.vram + ((high_addr_nibble << 8) - 0x8000);
        case 0xA:
        case 0xB:
            return gb->cart.external_ram_bank + ((high_addr_nibble << 8) - 0xA000);
        case 0xC:
            return gb->mem.wram_0 + ((high_addr_nibble << 8) - 0xC000);
        case 0xD:
            return gb->mem.wram_1 + ((high_addr_nibble << 8) - 0xD000);
        case 0xE:
            return gb->mem.wram_0 + ((high_addr_nibble << 8) - 0xE000);
        case 0xF:
            return gb->mem.wram_1 + ((high_addr_nibble << 8) - 0xF000);
    }
    return NULL;
}

void write_byte(GB *gb, uint16_t addr, uint8_t data) {

    uint8_t *src, key_inputs = 0x0F, new_key_pressed = 0;

    if (addr < 0x8000) {
        gb->cart.mbc_write(&gb->cart, addr, data);
    } else if (addr < 0xA000) {
        /*if (gb->ppu.state == DATA_TRANSFER) {
            return;
        }*/
        gb->mem.vram[addr - 0x8000] = data;
        /*if (1) {
            printf("Write to VRAM! Addr: %04X - Data: %02X\n", addr, data);
        }*/
    } else if (addr < 0xC000) {
        gb->cart.external_ram_bank[addr - 0xA000] = data;
    } else if (addr < 0xD000) {
        gb->mem.wram_0[addr - 0xC000] = data;
        //gb->mem.echo[addr - 0xE000] = data;
        //printf("WRITE TO WRAM_0: Address: %04X Content: %02X\n", addr, data);
    } else if (addr < 0xE000) {
        gb->mem.wram_1[addr - 0xD000] = data;
    } else if (addr < 0xFE00) {
        // TODO Eliminar echo?
        //gb->mem.echo[addr - 0xE000] = data;
        if (addr < 0xF000) {
            gb->mem.wram_0[addr - 0xE000] = data;
        } else {
            gb->mem.wram_1[addr - 0xF000] = data;
        }
    } else if (addr < 0xFEA0) {
        gb->mem.oam[addr - 0xFE00] = data;
    } else if (addr < 0xFF00) {
        gb->mem.nu[addr - 0xFEA0] = data;
    } else if (addr < 0xFF80) {
        switch (addr & 0xFF) {
            case 0x00:

                //printf("%d %d %d %d %d %d %d %d\n",gb->keys[A],gb->keys[B],gb->keys[START],gb->keys[SELECT],gb->keys[UP],gb->keys[DOWN],gb->keys[RIGHT],gb->keys[LEFT]);

                switch ((data & 0x30) >> 4) {

                    case 0x1: // Buttons

                        if (gb->keys[START]) {
                            key_inputs &= 0xF7;
                            if (gb->joypad_reg & 0x08) {
                                new_key_pressed = 1;
                            }
                        }

                        if (gb->keys[SELECT]) {
                            key_inputs &= 0xFB;
                            if (gb->joypad_reg & 0x04) {
                                new_key_pressed = 1;
                            }
                        }

                        if (gb->keys[B]) {
                            key_inputs &= 0xFD;
                            if (gb->joypad_reg & 0x02) {
                                new_key_pressed = 1;
                            }
                        }

                        if (gb->keys[A]) {
                            key_inputs &= 0xFE;
                            if (gb->joypad_reg & 0x01) {
                                new_key_pressed = 1;
                            }
                        }

                        break;

                    case 0x2: // Direction keys
                            
                            if (gb->keys[DOWN]) {
                                key_inputs &= 0xF7;
                                if (gb->joypad_reg & 0x08) {
                                    new_key_pressed = 1;
                                }
                            }

                            if (gb->keys[UP]) {
                                key_inputs &= 0xFB;
                                if (gb->joypad_reg & 0x04) {
                                    new_key_pressed = 1;
                                }
                            }

                            if (gb->keys[LEFT]) {
                                key_inputs &= 0xFD;
                                if (gb->joypad_reg & 0x02) {
                                    new_key_pressed = 1;
                                }
                            }

                            if (gb->keys[RIGHT]) {
                                key_inputs &= 0xFE;
                                if (gb->joypad_reg & 0x01) {
                                    new_key_pressed = 1;
                                }
                                //printf("%02X\n", key_inputs);
                            }

                        break;
                    
                    //case 0x3: // None
                }
                /*if (new_key_pressed) {
                    joypad_interrupt(gb);
                    printf("YAY\n");
                }*/
                //printf("OLD: %01X - ", gb->joypad_reg&0xF);
                gb->joypad_reg = (gb->joypad_reg & 0xC0) | (data & 0x30) | key_inputs;
                //printf("NEW: %01X \n", gb->joypad_reg&0xF);
                return;
            case 0x02:
                if (data == 0x81) {
                    printf("\033[31;1;4m%c\033[0m", (char)gb->mem.io[addr-0xFF01]);
                }
                return;
            case 0x04: // DIV
                gb->timer.div = 0;
                return;
            case 0x05: // TIMA
                gb->timer.tima = data;
                return;
            case 0x06: // TMA
                gb->timer.tma = data;
                return;
            case 0x07: // TAC
                gb->timer.tac = data;
                return;
            case 0x0F:
                gb->cpu.int_flag = data;
                return;
            case 0x46: // DMA
                src = get_ptr_at_high_nibble(gb, data);
                if (src == NULL) {
                    return;
                    printf("FAIL!!\n");
                }
                
                memcpy(gb->mem.oam, src, 160);
                return;

            //PPU
            case 0x40:
                gb->ppu.lcdc = data;
                /*if (data & 0x80) {
                    printf("TURN ON LCD\n");
                } else {
                    printf("TURN OFF LCD\n");
                }*/
                return;
            case 0x41:
                gb->ppu.stat = (gb->ppu.stat & 0x83) | (data & 0x7C);
                return;
            case 0x42:
                gb->ppu.scy = data;
                return;
            case 0x43:
                gb->ppu.scx = data;
                return;
            case 0x44:
                /*gb->ppu.ly = 0;
                gb->ppu.ticks = 0;
                gb->ppu.state = OAM_SEARCH;*/
                //printf("Write to LY\n");
                return;
            case 0x45:
                gb->ppu.lyc = data;
                return;
            case 0x47:
                gb->ppu.bgp = data;
                return;
            case 0x48:
                gb->ppu.obp0 = data;
                return;
            case 0x49:
                gb->ppu.obp1 = data;
                return;
            case 0x4A:
                gb->ppu.wy = data;
                return;
            case 0x4B:
                gb->ppu.wx = data;
                return;
            default:
                gb->mem.io[addr - 0xFF00] = data;
                return;
        }
        
        
    } else if (addr < 0xFFFF) {
        gb->mem.hram[addr - 0xFF80] = data;
    } else {
        gb->mem.interr_enable_reg = data;
    }

}

/*void write_byte(GB *gb, uint16_t addr, uint8_t data) {
    
    if (addr < 0xE000) {

        if (addr < 0xA000) {

            if (addr < 0x8000) {

                if (addr < 0x4000) { // ROM Bank 0: 0x0000 - 0x3FFF

                    gb->mem.rom_bank_00[addr] = data;

                } else { // ROM Bank 1-nn: 0x4000 - 0x7FFF

                    gb->mem.rom_bank_01__NN[addr - 0x4000] = data;

                }

            } else { // VRAM: 0x8000 - 0x9FFF

                gb->mem.vram[addr - 0x8000] = data;

            }

        } else {

            if (addr < 0xD000) {

                if (addr < 0xC000) { // External RAM: 0xA000 - 0xBFFF

                    gb->mem.rom_bank_00[addr - 0xA000] = data;

                } else { // WRAM 0: 0xC000 - 0xCFFF

                    gb->mem.wram_0[addr - 0xC000] = data;

                }


            } else { // WRAM 1: 0xD000 - 0xDFFF

                gb->mem.wram_1[addr - 0xD000] = data;

            }

        }

    } else {

        if (addr < 0xFF00) {

            if (addr < 0xFEA0) {

                if (addr < 0xFE00) { // Echo: 0xE000 - 0xFDFF

                    if (addr < 0xF000) {
                        gb->mem.wram_0[addr - 0xE000] = data;
                    } else {
                        gb->mem.wram_1[addr - 0xF000] = data;
                    }

                } else { // Oam: 0xFE00 - 0xFE9F

                    gb->mem.oam[addr - 0xFE00] = data;

                }

            } else { // NU: 0xFEA0 - 0xFEFF

                gb->mem.nu[addr - 0xFEA0] = data;

            }

        } else {

            if (addr >= 0xFF80) {

                if (addr < 0xFFFF) { // HRAM: 0xFF80 - 0xFFFE

                    gb->mem.hram[addr - 0xFF80] = data;

                } else { // Interrupt enable register: 0xFFFF

                    gb->mem.interr_enable_reg = data;

                }


            } else { // IO: 0xFF00 - 0xFF7F
                
                switch (addr) {
                    case 0xFF02:
                        if (data == 0x81) {
                            printf("\033[31;1;4m%c\033[0m", (char)gb->mem.io[addr-0xFF01]);
                        }
                        return;
                    case 0xFF04: // DIV
                        gb->timer.div = 0;
                        return;
                    case 0xFF05: // TIMA
                        gb->timer.tima = data;
                        return;
                    case 0xFF06: // TMA
                        gb->timer.tma = data;
                        return;
                    case 0xFF07: // TAC
                        gb->timer.tac = data;
                        return;
                    default:
                        gb->mem.io[addr - 0xFF00] = data;
                        return;
                }

            }


        }

    }

}*/

void write_word(GB *gb, uint16_t addr, uint16_t data) {
    write_byte(gb, addr, data & 0x00FF);
    write_byte(gb, addr+1, (data & 0xFF00)>>8);
}

uint8_t read_byte(GB *gb, uint16_t addr) {
    if (addr < 0x4000) {
        return gb->cart.rom_bank_00[addr];
    } else if (addr < 0x8000) {
        return gb->cart.rom_bank_01__NN[addr - 0x4000];
    } else if (addr < 0xA000) {
        /*if (gb->ppu.state == DATA_TRANSFER) {
            return 0xFF;
        }*/
        return gb->mem.vram[addr - 0x8000];
    } else if (addr < 0xC000) {
        return gb->cart.external_ram_bank[addr - 0xA000];
    } else if (addr < 0xD000) {
        return gb->mem.wram_0[addr - 0xC000];
    } else if (addr < 0xE000) {
        return gb->mem.wram_1[addr - 0xD000];
    } else if (addr < 0xFE00) {
        if (addr < 0xF000) {
            return gb->mem.wram_0[addr - 0xE000];
        } else {
            return gb->mem.wram_1[addr - 0xF000];
        }
        //return gb->mem.echo[addr - 0xE000];
    } else if (addr < 0xFEA0) {
        return gb->mem.oam[addr - 0xFE00];
    } else if (addr < 0xFF00) {
        return gb->mem.nu[addr - 0xFEA0];
    } else if (addr < 0xFF80) {
        switch (addr & 0xFF) {
            case 0x00:
                return gb->joypad_reg;
            case 0x04: // DIV
                return gb->timer.div;
            case 0x05: // TIMA
                return gb->timer.tima;
            case 0x06: // TMA
                return gb->timer.tma;
            case 0x07: // TAC
                return gb->timer.tac;
            case 0x0F: // Int Flag
                return gb->cpu.int_flag;


            //PPU
            case 0x40:
                return gb->ppu.lcdc;
            case 0x41:
                return gb->ppu.stat;
            case 0x42:
                return gb->ppu.scy;
            case 0x43:
                return gb->ppu.scx;
            case 0x44:
                return gb->ppu.ly;
            case 0x45:
                return gb->ppu.lyc;
            case 0x47:
                return gb->ppu.bgp;
            case 0x48:
                return gb->ppu.obp0;
            case 0x49:
                return gb->ppu.obp1;
            case 0x4A:
                return gb->ppu.wy;
            case 0x4B:
                return gb->ppu.wx;

            default:
                return gb->mem.io[addr - 0xFF00];
                //return 0xFF;
        }
    } else if (addr < 0xFFFF) {
        return gb->mem.hram[addr - 0xFF80];
    } else {
        return gb->mem.interr_enable_reg;
    }

    return 0;
}

/*uint8_t read_byte(GB *gb, uint16_t addr) {

    if (addr < 0xE000) {

        if (addr < 0xA000) {

            if (addr < 0x8000) {

                if (addr < 0x4000) { // ROM Bank 0: 0x0000 - 0x3FFF

                    return gb->mem.rom_bank_00[addr];

                } else { // ROM Bank 1-nn: 0x4000 - 0x7FFF

                    return gb->mem.rom_bank_01__NN[addr - 0x4000];

                }

            } else { // VRAM: 0x8000 - 0x9FFF

                return gb->mem.vram[addr - 0x8000];

            }

        } else {

            if (addr < 0xD000) {

                if (addr < 0xC000) { // External RAM: 0xA000 - 0xBFFF

                    return gb->mem.rom_bank_00[addr - 0xA000];

                } else { // WRAM 0: 0xC000 - 0xCFFF

                    return gb->mem.wram_0[addr - 0xC000];

                }


            } else { // WRAM 1: 0xD000 - 0xDFFF

                return gb->mem.wram_1[addr - 0xD000];

            }

        }

    } else {

        if (addr < 0xFF00) {

            if (addr < 0xFEA0) {

                if (addr < 0xFE00) { // Echo: 0xE000 - 0xFDFF

                    if (addr < 0xF000) {
                        return gb->mem.wram_0[addr - 0xE000];
                    } else {
                        return gb->mem.wram_1[addr - 0xF000];
                    }

                } else { // Oam: 0xFE00 - 0xFE9F

                    return gb->mem.oam[addr - 0xFE00];

                }

            } else { // NU: 0xFEA0 - 0xFEFF

                return gb->mem.nu[addr - 0xFEA0];

            }

        } else {

            if (addr >= 0xFF80) {

                if (addr < 0xFFFF) { // HRAM: 0xFF80 - 0xFFFE

                    return gb->mem.hram[addr - 0xFF80];

                } else { // Interrupt enable register: 0xFFFF

                    return gb->mem.interr_enable_reg;

                }


            } else { // IO: 0xFF00 - 0xFF7F
                
                switch (addr) {
                    case 0xFF04: // DIV
                        return gb->timer.div;
                    case 0xFF05: // TIMA
                        return gb->timer.tima;
                    case 0xFF06: // TMA
                        return gb->timer.tma;
                    case 0xFF07: // TAC
                        return gb->timer.tac;
                    default:
                        return gb->mem.io[addr - 0xFF00];
                }

            }


        }

    }

}*/

uint16_t read_word(GB *gb, uint16_t addr) {
    return read_byte(gb, addr+1)<<8 | read_byte(gb, addr);
}

/*void _debug_mem(Memory *mem, uint16_t start_addr, uint16_t end_addr) {

    if (gb->mem.rom == NULL) {
        return;
    }

    printf("\n         00 01 02 03 04 05 06 07\n       -------------------------\n0x%04x | ", start_addr);
    for (int i=start_addr; i<=end_addr; ++i) {
        if (i%8==0 && i!= start_addr) {
            printf("--> ");
            for (int k=i-8; k<i; ++k) {
                if (read_byte(mem, k) >= 32) {
                    printf("%c ", read_byte(mem, k));
                } else {
                    printf(". ");
                }
            }
            printf("\n0x%04X | ", i);
        }
        printf("%02X ", read_byte(mem, i));
    }
    printf("\n");

}*/