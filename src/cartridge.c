#include "cartridge.h"

#include <time.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>


uint16_t ext_ram_size[4] = {0, 2048, 8192, 32768};

void no_mbc(Cartridge *cart, uint16_t addr, uint8_t data);
void mbc1(Cartridge *cart, uint16_t addr, uint8_t data);
void mbc3_ram(Cartridge *cart, uint16_t addr, uint8_t data);

int load_rom(Cartridge *cart, char *rom_name) {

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
    cart->rom_size = s.st_size;
    cart->rom = mmap(0, s.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (cart->rom == MAP_FAILED) {
        perror("Error loading the ROM into cartory");
        return 1;
    }
    close(fd);

    //printf("\"%s\" (%ldKB) was loaded correctly\n", rom_name, s.st_size >> 10);
    //cart->external_ram = (uint8_t*)calloc(ext_ram_size[cart->rom[0x149]], sizeof(uint8_t));
    cart->external_ram = NULL;
    if (ext_ram_size[cart->rom[0x149]] > 0) {

        char save_name[100];
        strcpy(save_name, rom_name);
        save_name[strlen(save_name) - 2] = '\0';
        strcat(save_name, "sav");
        int fd = open(save_name, O_RDWR | O_CREAT, 0664);
        if (fd < 0) {
            perror("Error opening the rom");
            return 1;
        }

        ftruncate(fd, ext_ram_size[cart->rom[0x149]]);
        cart->external_ram = mmap(0, ext_ram_size[cart->rom[0x149]], PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
        if (cart->external_ram == MAP_FAILED) {
            perror("Error loading the External Ram");
            return 1;
        }

        close(fd);


    }
    

    // Temp until I implement MBC's
    cart->rom_bank_00 = cart->rom;
    cart->rom_bank_01__NN = cart->rom + 0x4000;
    cart->rom_bank_no = 0x01;

    cart->external_ram_bank = cart->external_ram;
    cart->last_written_mbc = 0xFF;

    switch (cart->rom[0x147]) {

        case 0x00:
            printf("No MBC\n");
            cart->mbc_write = no_mbc;
            break;
        case 0x01:
            printf("MBC1\n");
            cart->mbc_write = mbc1;
            break;
        case 0x13:
        case 0x10:
            printf("MBC3+RAM\n");
            cart->mbc_write = mbc3_ram;
            break;
        default:
            printf("Missing MBC combo %02X\n", cart->rom[0x147]);
            return 1;
    }
    printf("External RAM: %d\n", ext_ram_size[cart->rom[0x149]]);

    return 0;
}

void free_cartridge(Cartridge *cart) {

    if (cart->external_ram != NULL || cart->external_ram != MAP_FAILED) {
        munmap(cart->external_ram, ext_ram_size[cart->rom[0x149]]);
    }

    if (cart->rom != NULL || cart->rom != MAP_FAILED) {
        munmap(cart->rom, cart->rom_size);
    }

    //free(cart->external_ram);

    

}

void no_mbc(Cartridge *cart, uint16_t addr, uint8_t data) {



}

void mbc1(Cartridge *cart, uint16_t addr, uint8_t data) {

    //printf("DATA: %02X\n", data);
    if (addr < 0x2000) {
        //printf("%d\n",data);
    } else if (addr < 0x4000) {
        //printf("LOWER 5 bits: %02X\n");

        cart->rom_bank_no = (cart->rom_bank_no & 0x60) | (data & 0x1F);
        
    } else if (addr < 0x6000) {

        cart->rom_bank_no = (cart->rom_bank_no & 0x1F) | (data << 5);

    } else {
        //printf("ERR\n");
        printf("%02X\n",data);
    }

    switch (cart->rom_bank_no) {
        case 0x00:
        case 0x20:
        case 0x40:
        case 0x60:
            ++cart->rom_bank_no;
            break;
    }
    printf("%d\n", cart->rom_bank_no);
    cart->rom_bank_01__NN = cart->rom + 16384*cart->rom_bank_no;


}

void mbc3_ram(Cartridge *cart, uint16_t addr, uint8_t data) {

    time_t rawtime;
    struct tm *timeinfo;

    if (addr < 0x2000) {
        //printf("%d\n",data);
    } else if (addr < 0x4000) {
        if (data == 0) {
            cart->rom_bank_01__NN = cart->rom + 16384;
        } else {
            cart->rom_bank_01__NN = cart->rom + 16384*(data&0x7F);
        }
    } else if (addr < 0x6000) {
        if (data <= 3) {
            cart->external_ram_bank = cart->external_ram + 8192*data;
            //printf("Changed RAM bank to %d\n", (cart->external_ram_bank-cart->external_ram)/8192);
        } else if ( (data <= 0x0C) && (data >= 0x08) ) {
            cart->external_ram_bank = &cart->rtc[data - 0x08];
        }
    } else {
        if (cart->last_written_mbc == 0x00 && data == 0x01) {

            time ( &rawtime );
            timeinfo = localtime ( &rawtime );
            cart->rtc[0] = timeinfo->tm_sec;
            cart->rtc[0] = timeinfo->tm_min;
            cart->rtc[0] = timeinfo->tm_hour;
            cart->rtc[0] = 0x00;
            cart->rtc[4] = 0x00;

        }

        cart->last_written_mbc = data;
        //printf("ERR\n");
        //printf("%02X\n",data);
    }

}
