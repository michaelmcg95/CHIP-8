#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define PROG_START  0x200
#define HIGH_NIBBLE(x) ((x) & 0xF0) >> 4
#define LOW_NIBBLE(x) (x) & 0x0F
#define IMM_ADDR(BYTE1, BYTE2) (((uint16_t) LOW_NIBBLE(BYTE1)) << 8) + BYTE2
// #define OPCODE(x)  (((x) & 0xF000) >> 12)
// #define REG_X(x)   (((x) & 0x0F00) >> 8)
// #define REG_Y(x)   (((x) & 0x00F0) >> 4)
// #define NIB_N(x)   ((x) & 0x000F)
// #define IMM_NUM(x) ((x) & 0x00FF)
// #define IMM_ADDR(x)((x) & 0x0FFF)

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

    char* lineptr = NULL;
    size_t n;
    // load the program
    for (int i = PROG_START; getline(&lineptr, &n, prog_file) != -1;) {
        uint16_t instr = (uint16_t) strtol(lineptr, NULL, 16);
        // use big endian format
        ram[i] = instr >> 8;
        printf("%x ", ram[i]);
        ++i;
        ram[i] = instr & 0x00FF;
        printf("%x\n", ram[i]);
        ++i;
    }

    // run the program
    for (;;) {
        // convert back to little endian format
        uint8_t op_byte1 = ram[pc++];
        uint8_t op_byte2 = ram[pc++];
        uint8_t opcode = HIGH_NIBBLE(op_byte1);
        uint8_t reg_x = LOW_NIBBLE(op_byte1);
        uint8_t reg_y = HIGH_NIBBLE(op_byte2);
        uint8_t nib =  LOW_NIBBLE(op_byte2);
        uint8_t imm_num = op_byte2;
        uint16_t imm_addr = IMM_ADDR(op_byte1, op_byte2);

        // uint16_t instr = ((uint16_t) ram[pc] << 8) + ram[pc + 1];
        printf("%x%x%x%x\n", opcode, reg_x, reg_y, nib);

        // execute the instruction
        switch (opcode) {
            case 0:
                if (op_byte2 = 0xE0) {
                    // clear screen
                    break;
                }
            case 1:
                // jump
                pc = imm_addr;
                break;
            case 6:
                // set register
                regs[reg_x] = op_byte2;
                break;
            case 7:
                // add to register
                regs[reg_x] += op_byte2;
                break;
            case 0xA:
                // set index register
                index_reg = imm_addr;
                break;
            case 0xD:
                // draw on display
                uint8_t x_coord = regs[reg_x];
                uint8_t y_coord = regs[reg_y];
                uint8_t pixels_to_draw = nib;
                break;
            default:
                // unrecognized instruction
                fprintf(stderr, "unknown instruction %x%x\n", op_byte1, op_byte2);
        }
    }





    return 0;
}