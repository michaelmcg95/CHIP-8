#include "chip8.h"
#include "io_sdl.h"

#define PROG_START  0x200
#define HIGH_NIBBLE(x) ((x) & 0xF0) >> 4
#define LOW_NIBBLE(x) (x) & 0x0F
#define IMM_ADDR(BYTE1, BYTE2) (((uint16_t) LOW_NIBBLE(BYTE1)) << 8) + BYTE2

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " FILENAME\n";
        return 1;
    }

    // TODO load from binary file
    

    std::ifstream prog_file(argv[1]);
    if (! prog_file.is_open()) {
        std::cerr << "Error opening " << argv[1] << std::endl;
        return 1;
    }

    // initialize "hardware"
    uint8_t ram[2048];
    uint8_t regs[16];
    uint16_t pc = PROG_START;
    uint16_t index_reg;
    uint8_t screen[VIRT_SCREEN_HEIGHT * VIRT_SCREEN_WIDTH] = {0};

    uint16_t instr;
    std::string line;
    // load the program
    std::cout.fill('0');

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

    uint8_t width, height, x_coord, y_coord;
    bool flipped_bit;
    // bool wait_next_frame = false;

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
                ram[index_reg] = 0xff;
                ram[index_reg+1] = 0x99;
                nib = 2;
                regs[reg_x] = 57;
                regs[reg_y] = 1;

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

                uint8_t sprite_row, to_next_row;
                uint8_t *screen_ptr, *sprite_ptr;
                
                to_next_row = VIRT_SCREEN_WIDTH - width;
                screen_ptr = screen + y_coord * VIRT_SCREEN_WIDTH + x_coord;
                sprite_ptr = ram + index_reg;
                // XOR sprite to screen
                for (int row = 0; row < height; ++row) {
                    sprite_row = *sprite_ptr;
                    uint8_t mask = 0b10000000;
                    for (int col = 0; col < width; ++col) {
                        if (sprite_row & mask) {
                            flipped_bit |= 1;
                            *screen_ptr ^= 1;
                        }
                        ++screen_ptr;
                        mask >>= 1;

                    }
                    screen_ptr += to_next_row;
                    ++sprite_ptr;
                }

                io.put_sprite(screen, x_coord, y_coord, width, height);
                break;

            default:
                // unrecognized instruction
                std::cerr << "unknown instruction " << (int) instr_byte1 << (int) instr_byte2;
        }
    }

    return 0;
}