#ifndef CARTRIDGE_H
#define CARTRIDGE_H

#include <stdint.h>

typedef enum {
    SECONDS, MINUTES, HOURS, DAYS, OTHER
} RTC_Regs;

typedef struct Cartridge {

    uint32_t rom_size;
    uint8_t *rom;
    uint8_t *rom_bank_00;
    uint8_t *rom_bank_01__NN;
    uint8_t rom_bank_no;
    uint8_t last_written_mbc;
    uint8_t rtc[5];   // Holds the rtc register last requested by the game
                        // Ill do a proper rtc and mbc struct later... maybe
    

    uint8_t *external_ram;
    uint8_t *external_ram_bank;
    uint8_t ram_locked;

    void (*mbc_write)(struct Cartridge *cart, uint16_t, uint8_t);

} Cartridge;

int load_rom(Cartridge *cart, char *rom_name);

void free_cartridge(Cartridge *cart);

#endif /* CARTRIDGE_H */
