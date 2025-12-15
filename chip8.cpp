#include "chip8.h"
#include "io_sdl.h"

#define PROG_START  0x200
#define HIGH_NIBBLE(x) ((x) & 0xF0) >> 4
#define LOW_NIBBLE(x) (x) & 0x0F
#define IMM_ADDR(BYTE1, BYTE2) (((uint16_t) LOW_NIBBLE(BYTE1)) << 8) + BYTE2

// display contents of screen
// void print_screen(uint8_t screen[][VIRT_SCREEN_WIDTH]) {
//     for (int r = 0; r < VIRT_SCREEN_HEIGHT; ++r) {
//         for(int c = 0; c < VIRT_SCREEN_WIDTH; ++c) {
//             std::cout << (screen[r][c] ? '1' : '0');
//         }
//         std::cout << std::endl;
//     }
// }

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " FILENAME\n";
        return 1;
    }
    std::ifstream prog_file(argv[1]);
    if (! prog_file.is_open()) {
        std::cerr << "Error opening " << argv[1] << std::endl;
        return 1;
    }

    // initialize hardware
    uint8_t ram[2048];
    uint8_t regs[16];
    uint16_t pc = PROG_START;
    uint16_t index_reg;
    uint8_t screen[VIRT_SCREEN_HEIGHT][VIRT_SCREEN_WIDTH] = {0};

    uint16_t instr;
    std::string line;
    // load the program
    std::cout.fill('0');
    // TODO load from binary file
    for (int i = PROG_START; ! getline(prog_file, line).eof();) {
        instr = (uint16_t) stoi(line, nullptr, 16);
        // use big endian format
        ram[i] = instr >> 8;
        // std::cout << std::setw(2) << std::hex << (int) ram[i]  << ' ';
        ++i;
        ram[i] = instr & 0x00FF;
        // std::cout << std::setw(2) << (int) ram[i] << std::endl;
        ++i;
    }
    prog_file.close();

    uint8_t width, height, row, x_coord, y_coord;
    bool flipped_bit;
    bool wait_next_frame = false;

    IO_SDL io = IO_SDL();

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
        std::cout << std::hex << std::setw(2) << (int) instr_byte1 
                  << std::setw(2) <<(int) instr_byte2 << std::endl;
        // execute the instruction
        switch (opcode) {
            case 0:
                if (instr_byte2 == 0xE0) {
                    // clear screen
                    memset(screen, 0, sizeof(screen));
                    io.clear_screen();
                    // print_screen(screen);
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

                // test data
                index_reg = 0x40;
                ram[index_reg] = 0xb5;
                ram[index_reg+1] = 0x99;
                nib = 2;
                regs[reg_x] = 2;
                regs[reg_y] = 2;

                flipped_bit = false;
                x_coord = regs[reg_x];

                // account for wrap around
                y_coord = regs[reg_y] + (x_coord >> 6);
                x_coord &= 0b00111111;

                height = nib;

                // check if sprite is offscreen
                if (y_coord >= VIRT_SCREEN_HEIGHT) {
                    break;
                }

                // truncate if part of sprite is offscreen
                if (y_coord + height > VIRT_SCREEN_HEIGHT) {
                    height = VIRT_SCREEN_HEIGHT - y_coord;
                }
                width = 8;
                if (x_coord + width > VIRT_SCREEN_WIDTH) {
                    width = VIRT_SCREEN_WIDTH - x_coord;
                }

                uint8_t sprite_row;
                uint8_t mask;
                row = y_coord;
                for (uint16_t i = index_reg; i < index_reg + height; ++i) {
                    sprite_row = ram[i];
                    mask = 0b10000000;
                    for (uint8_t col = x_coord; col < x_coord + width; ++col) {
                        if (sprite_row & mask) {
                            flipped_bit |= 1;
                            screen[row][col] ^= 1;
                        }
                        mask >>= 1;
                    }
                    ++row;
                }

                io.put_sprite(screen, x_coord, y_coord, width, height);
                // print_screen(screen);
                break;
            default:
                // unrecognized instruction
                std::cerr << "unknown instruction " << (int) instr_byte1 << (int) instr_byte2;
        }
    }

    return 0;
}