#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define SCREEN_WIDTH 64
#define SCREEN_HEIGHT 32
#define PROG_START  0x200
#define HIGH_NIBBLE(x) ((x) & 0xF0) >> 4
#define LOW_NIBBLE(x) (x) & 0x0F
#define IMM_ADDR(BYTE1, BYTE2) (((uint16_t) LOW_NIBBLE(BYTE1)) << 8) + BYTE2

// display contents of screen
void print_screen(uint8_t screen[][SCREEN_WIDTH / 8]) {
    for (int r = 0; r < SCREEN_HEIGHT; ++r) {
        for(int c = 0; c < SCREEN_WIDTH / 8; ++c) {
            printf("%02x ", screen[r][c]);
        }
        printf("\n");
    }

}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s FILENAME\n", argv[0]);
        return 1;
    }
    FILE* prog_file = fopen(argv[1], "r");
    if (prog_file == NULL) {
        fprintf(stderr, "Error opening %s\n", argv[1]);
        return 1;
    }

    // initialize hardware
    uint8_t ram[2048];
    uint8_t regs[16];
    uint16_t pc = PROG_START;
    uint16_t index_reg;
    uint8_t screen[SCREEN_HEIGHT][SCREEN_WIDTH / 8] = {0};

    char* lineptr = NULL;
    size_t n;
    // load the program
    for (int i = PROG_START; getline(&lineptr, &n, prog_file) != -1;) {
        uint16_t instr = (uint16_t) strtol(lineptr, NULL, 16);
        // use big endian format
        ram[i] = instr >> 8;
        // printf("%x ", ram[i]);
        ++i;
        ram[i] = instr & 0x00FF;
        // printf("%x\n", ram[i]);
        ++i;
    }
    fclose(prog_file);
    free(lineptr);

    // run the program
    for (;;) {
        // decode the instruction
        uint8_t instr_byte1 = ram[pc++];
        uint8_t instr_byte2 = ram[pc++];
        uint8_t opcode = HIGH_NIBBLE(instr_byte1);
        uint8_t reg_x = LOW_NIBBLE(instr_byte1);
        uint8_t reg_y = HIGH_NIBBLE(instr_byte2);
        uint8_t nib =  LOW_NIBBLE(instr_byte2);
        // uint8_t imm_num = instr_byte2;
        uint16_t imm_addr = IMM_ADDR(instr_byte1, instr_byte2);

        printf("%x%x%x%x\n", opcode, reg_x, reg_y, nib);

        // execute the instruction
        switch (opcode) {
            case 0:
                if (instr_byte2 == 0xE0) {
                    // clear screen
                    memset(screen, 0, sizeof(screen));
                    //TODO update display
                    print_screen(screen);
                    break;
                }
            case 1:
                // jump
                pc = imm_addr;
                break;
            case 6:
                // set register
                regs[reg_x] = instr_byte2;
                break;
            case 7:
                // add to register
                regs[reg_x] += instr_byte2;
                break;
            case 0xA:
                // set index register
                index_reg = imm_addr;
                break;
            case 0xD:
                // draw sprite
                // index_reg = 0x40;
                // ram[index_reg] = 0xff;
                // ram[index_reg+1] = 0xff;
                // nib = 2;
                // regs[reg_x] = 61;
                // regs[reg_y] = 1;

                bool flipped_bit = false;

                // get row and col in screen array
                uint8_t x_coord = regs[reg_x];
                uint8_t col = x_coord >> 3;
                // account for wrap around
                uint8_t row = regs[reg_y] + (col >> 3);
                col &= 0b00000111;
                uint8_t height = nib;
                uint8_t misalignment = x_coord & 0b00000111;
                if (misalignment) {
                    // sprite straddles two columns
                    for (uint16_t i = index_reg; i < index_reg + height; ++i) {
                        // draw left part of sprite
                        uint8_t sprite_left = ram[i] >> misalignment;
                        flipped_bit |= screen[row][col] & sprite_left;
                        screen[row][col] ^= sprite_left;
                        // draw right part of sprite, if on screen
                        if (col < 7) {
                            uint8_t sprite_right = ram[i] << (8 - misalignment);
                            flipped_bit |= screen[row][col + 1] & sprite_right;
                            screen[row][col + 1] ^= sprite_right;
                        }
                        row++;
                    }
                } else {
                    // sprite is aligned with screen col
                    for (uint16_t i = index_reg; i < index_reg + height; ++i) {
                        flipped_bit |= screen[row][col] & ram[i];
                        screen[row][col] ^= ram[i];
                        row++;
                    }
                }

                // TODO update display
                print_screen(screen);
                break;
            default:
                // unrecognized instruction
                fprintf(stderr, "unknown instruction %x%x\n", instr_byte1, instr_byte2);
        }
    }





    return 0;
}