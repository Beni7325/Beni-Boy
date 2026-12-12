#include <stdio.h>
#include <stdlib.h>
#include "instructions.h"
#include "interrupts.h"
#include "gb.h"


extern const Instruction instructions[256], cb_instructions[256];

void execute_cpu_cycle(GB *gb) {
    
    // Remaining cycles of the currently executed instruction
    //static uint8_t remaining_cycles = 0;

    if (gb->cpu.remaining_cycles == 0) {

        if (gb->cpu.halted) {
            if (gb->cpu.int_flag & 0x1F & gb->mem.interr_enable_reg) {
                gb->cpu.halted = 0;
            } else {
                gb->cpu.remaining_cycles = 4; // TODO check if it waits another 4 cycles for an int
            }
        }

        if (!gb->cpu.halted) {

            if (gb->cpu.ime) {
                // If theres *at least* one interrupt request
                if (gb->cpu.int_flag & 0x1F & gb->mem.interr_enable_reg) {
                    handle_interrupts(gb);
                    if (gb->cpu.remaining_cycles != 0) {
                        return;
                    }
                }
            } else if (gb->cpu.ime_delay) {
                gb->cpu.ime = 1;
                gb->cpu.ime_delay = 0;
            }

            uint8_t opcode = read_byte(gb, gb->cpu.pc);
            if (opcode == 0xCB) {
                // To do cb instructions
                opcode = read_byte(gb, gb->cpu.pc+1);
                if (cb_instructions[opcode].func == NULL) {
                    printf("Unimplemented CB instruction \"%s\"\n", cb_instructions[opcode].mnemonic);
                    free_mem(&gb->mem);
                    exit(1);
                }
                //printf("A: %02X F: %02X B: %02X C: %02X D: %02X E: %02X H: %02X L: %02X SP: %04X PC: 00:%04X (%02X %02X %02X %02X)\n", gb->cpu.A, gb->cpu.F, gb->cpu.B, gb->cpu.C, gb->cpu.D, gb->cpu.E, gb->cpu.H, gb->cpu.L, gb->cpu.sp, gb->cpu.pc,read_byte(gb, gb->cpu.pc),read_byte(gb, gb->cpu.pc+1),read_byte(gb, gb->cpu.pc+2),read_byte(gb, gb->cpu.pc+3));
                //printf("%04X: %s", gb->cpu.pc, cb_instructions[opcode].mnemonic); printf("      \tRegs: %04X %04X %04X %04X sp: %04X pc: %04X x: %02X ly: %02X\n", gb->cpu.AF, gb->cpu.BC, gb->cpu.DE, gb->cpu.HL, gb->cpu.sp, gb->cpu.pc, gb->ppu.curr_pxl, gb->ppu.ly);
                gb->cpu.pc += cb_instructions[opcode].length;
                gb->cpu.remaining_cycles = cb_instructions[opcode].cycles;
                gb->cpu.remaining_cycles += cb_instructions[opcode].func(gb);
            } else {
                if (instructions[opcode].func == NULL) {
                    printf("Unimplemented instruction \"%s\"\n", instructions[opcode].mnemonic);
                    free_mem(&gb->mem);
                    exit(1);
                }
                //printf("A: %02X F: %02X B: %02X C: %02X D: %02X E: %02X H: %02X L: %02X SP: %04X PC: 00:%04X (%02X %02X %02X %02X)\n", gb->cpu.A, gb->cpu.F, gb->cpu.B, gb->cpu.C, gb->cpu.D, gb->cpu.E, gb->cpu.H, gb->cpu.L, gb->cpu.sp, gb->cpu.pc, read_byte(gb, gb->cpu.pc),read_byte(gb, gb->cpu.pc+1),read_byte(gb, gb->cpu.pc+2),read_byte(gb, gb->cpu.pc+3));
                //printf("%04X: %s", gb->cpu.pc, instructions[opcode].mnemonic); for(int m=1;m<instructions[opcode].length;++m) printf(" %02X", read_byte(gb, m+gb->cpu.pc)); printf("      \tRegs: %04X %04X %04X %04X sp: %04X pc: %04X x: %02X ly: %02X\n", gb->cpu.AF, gb->cpu.BC, gb->cpu.DE, gb->cpu.HL, gb->cpu.sp, gb->cpu.pc, gb->ppu.curr_pxl, gb->ppu.ly);
                gb->cpu.pc += instructions[opcode].length;
                gb->cpu.remaining_cycles = instructions[opcode].cycles;
                gb->cpu.remaining_cycles += instructions[opcode].func(gb);
            }

        }

    }

    --gb->cpu.remaining_cycles;
}
