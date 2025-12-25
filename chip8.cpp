#include "chip8.h"
#include "io_sdl.h"

void unknown_instruction(uint8_t instr_byte1, uint8_t instr_byte2) {
    std::cerr.fill('0');
    std::cerr << std::hex << "unknown instruction " << std::setw(2)
        << (int) instr_byte1  << ' ' << std::setw(2) << (int) instr_byte2
        << '\n';
    exit(1);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " FILENAME\n";
        return 1;
    }

    // set random seed
    srand(time(NULL));

    // initialize "hardware"
    uint8_t ram[RAM_SIZE];
    uint8_t regs[16];
    uint8_t stack_index = 0;
    uint16_t call_stack[CALL_STACK_SIZE];
    uint16_t pc = PROG_START;
    uint16_t index_reg;
    uint8_t screen[VIRT_SCREEN_HEIGHT * VIRT_SCREEN_WIDTH] = {0};
    uint8_t delay_timer = 0;
    uint8_t sound_timer = 0;

    // load font
    std::ifstream font_file("font", std::ios::binary | std::ios::in);
    if (! font_file.is_open()) {
        std::cerr << "Error opening font file\n";
        return 1;
    }
    font_file.seekg(0, std::ios::end);
    int font_len = static_cast<int>(font_file.tellg());
    font_file.seekg(0);
    font_file.read(reinterpret_cast<char*>(ram + FONT_START), font_len);
    if (font_file.fail()) {
        std::cerr << "Error reading font file\n";
        return 1;
    }
    font_file.close();

    // load from binary file
    std::ifstream prog_file(argv[1], std::ios::binary | std::ios::in);
    if (! prog_file.is_open()) {
        std::cerr << "Error opening " << argv[1] << std::endl;
        return 1;
    }
    prog_file.seekg(0, std::ios::end);
    int prog_len = static_cast<int>(prog_file.tellg());
    prog_file.seekg(0);
    prog_file.read(reinterpret_cast<char*>(ram + PROG_START), prog_len);
    if (prog_file.fail()) {
        std::cerr << "Error reading " << argv[1] << '\n';
        return 1;
    }
    prog_file.close();

    // variable declarations
    uint8_t width, height, x_coord, y_coord, flipped_bit, key, char_offset;
    bool wait_next_frame = false;
    bool running = true;

    // initialize IO module
    IO_SDL io = IO_SDL();

    uint32_t next_frame_timestamp = io.get_timestamp() + MS_PER_FRAME;
    uint32_t curr_timestamp;

    // run the program
    while (running) {
        curr_timestamp = io.get_timestamp();
        // limit screen updates to once per frame
        if (wait_next_frame && curr_timestamp < next_frame_timestamp) {
            wait_next_frame = false;
            io.wait(next_frame_timestamp - curr_timestamp);
        }

        // handle events and decrement timers once per frame
        if (curr_timestamp >= next_frame_timestamp) {
            next_frame_timestamp = curr_timestamp + MS_PER_FRAME;
            if (delay_timer > 0) {
                --delay_timer;
            }
            if (sound_timer > 0) {
                --sound_timer;
            }
            io.handle_events();
            running = ! io.get_user_quit();
        }

        // decode the instruction
        uint8_t instr_byte1 = ram[pc++];
        uint8_t instr_byte2 = ram[pc++];
        uint8_t high_nib = HIGH_NIBBLE(instr_byte1);
        uint8_t reg_x = LOW_NIBBLE(instr_byte1);
        uint8_t reg_y = HIGH_NIBBLE(instr_byte2);
        uint8_t nib =  LOW_NIBBLE(instr_byte2);
        uint16_t imm_addr = IMM_ADDR(instr_byte1, instr_byte2);
        // std::cout << std::hex << std::setw(2) << (int) instr_byte1 
        //           << std::setw(2) <<(int) instr_byte2 << std::endl;
        // execute the instruction
        switch (high_nib) {
        case 0:
            if (instr_byte2 == 0xE0) {
                // 00E0 clear screen
                memset(screen, 0, sizeof(screen));
                io.clear_screen();
                wait_next_frame = true;
            } else if (instr_byte2 == 0xEE) {
                // 00EE: return from subroutine call
                --stack_index;
                pc = call_stack[stack_index];
            } else {
                unknown_instruction(instr_byte1, instr_byte2);
            }
            break;
        case 1:
            // 1NNN: jump 
            pc = imm_addr;
            break;
        case 2:
            // 2NNN: call subroutine
            call_stack[stack_index] = pc;
            ++stack_index;
            pc = imm_addr;
            break;
        case 3:
            // 3XNN: skip if equal
            if (regs[reg_x] == instr_byte2) {
                pc += 2;
            }
            break;
        case 4:
            // 4XNN: skip if not equal
            if (regs[reg_x] != instr_byte2) {
                pc += 2;
            }
            break;
        case 5:
            // 5XY0: skip if equal
            if (regs[reg_x] == regs[reg_y]) {
                pc += 2;
            }
            break;
        case 6:
            // 6XNN: set register
            regs[reg_x] = instr_byte2;
            break;
        case 7:
            // 7XNN: add to register
            regs[reg_x] += instr_byte2;
            break;
        case 8:
            if (nib == 0) {
                // 8XY0: set register 
                regs[reg_x] = regs[reg_y];
            } else if (nib == 1) {
                // 8XY1: bitwise OR
                regs[reg_x] |= regs[reg_y];
            } else if (nib == 2) {
                // 8XY2: bitwise AND
                regs[reg_x] &= regs[reg_y];
            } else if (nib == 3) {
                // 8XY3: bitwise XOR
                regs[reg_x] ^= regs[reg_y];
            } else if (nib == 4) {
                // 8XY4: add VX and VY
                uint16_t sum = regs[reg_x] + regs[reg_y];
                regs[reg_x] = sum & 0xFF;
                // set flag register if overflow
                if (sum & 0x100) {
                    regs[0x0F] = 1;
                }
            } else if (nib == 5) {
                // 8XY5: subtract VY from VX
                regs[0x0F] = regs[reg_x] > regs[reg_y] ? 1 : 0;
                regs[reg_x] -= regs[reg_y];
            } else if (nib == 6) {
                // 8XY6: shift right
                // TODO customize implementation
                regs[0x0F] = regs[reg_x] & 1;
                regs[reg_x] >>= 1;
            } else if (nib == 7) {
                // 8XY7: set VX = VY - VX
                regs[0x0F] = regs[reg_y] > regs[reg_x] ? 1 : 0;
                regs[reg_x] = regs[reg_y] - regs[reg_x];
            } else if (nib == 0x0E) {
                // 8XYE: shift left
                regs[0x0F] = regs[reg_x] & 0b10000000 ? 1 : 0;
                regs[reg_x] <<= 1;
            } else {
                unknown_instruction(instr_byte1, instr_byte2);
            }
            break;
        case 9:
            // 9XY0: skip if not equal
            if (regs[reg_x] != regs[reg_y]) {
                pc += 2;
            }
            break;
        case 0xA:
            // ANNN: set index register
            index_reg = imm_addr;
            break;
        case 0xB:
            // BNNN: jump with offset
            pc = imm_addr + regs[0];
            break;
        case 0xC:
            // CXNN: random
            regs[reg_x] = rand() & instr_byte2;
            break;
        case 0xD:
            // DXYN: draw sprite
            flipped_bit = 0;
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

            // XOR sprite to screen
            uint8_t sprite_row, to_next_row;
            uint8_t *screen_ptr, *sprite_ptr;
            to_next_row = VIRT_SCREEN_WIDTH - width;
            screen_ptr = screen + y_coord * VIRT_SCREEN_WIDTH + x_coord;
            sprite_ptr = ram + index_reg;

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
            regs[0xF] = flipped_bit;
            wait_next_frame = true;
            break;
        case 0xE:
            if (instr_byte2 == 0x9E) {
                // EX9E skip if key down
                if (io.key_is_down(regs[reg_x])) {
                    pc += 2;
                }
            } else if (instr_byte2 == 0xA1) {
                // EXA1 skip if key not down
                if (io.key_is_down(regs[reg_x]) == false) {
                    pc += 2;
                }

            } else {
                unknown_instruction(instr_byte1, instr_byte2);
            }
            break;
        case 0xF:
            switch (instr_byte2) {
            case 0x07:
                // FX07 set VX to value of delay timer
                regs[reg_x] = delay_timer;
                break;
            case 0x0A:
                // FX0A: getkey
                key = io.get_chip8_key();
                if (key == NO_KEY_READY) {
                    // repeat instruction until key is pressed
                    pc -= 2;
                    wait_next_frame = true;
                } else {
                    regs[reg_x] = key;
                }
                break;
            case 0x15:
                // FX15 set delay timer to VX
                delay_timer = regs[reg_x];
                break;
            case 0x18:
                // TODO implement sound output
                // FX1 set sound timer to VX
                sound_timer = regs[reg_x];
                break;
            case 0x1E:
                // FX1E add to index
                index_reg += regs[reg_x];
                // check for overflow
                if (index_reg > 0x0FFF) {
                    regs[0x0F] = 1; 
                }
                break;
            case 0x29:
                // FX29 set index to font character
                char_offset = (regs[reg_x] & 0x0F) * FONT_HEIGHT;
                index_reg = FONT_START + char_offset;
                break;
            case 0x33:
                // FX33 Binary coded decimal conversion
                for (int i = 2; i >= 0; --i) {
                    ram[index_reg + i] = regs[reg_x] % 10;
                    regs[reg_x] /= 10;
                }
                break;
            case 0x55:
                // FX55 store registers into memory
                memcpy(ram + index_reg, regs, reg_x + 1);
                break;
            case 0x65:
                // FX65 load registers from memory
                memcpy(regs, ram + index_reg, reg_x + 1);
                break;
            default:
                unknown_instruction(instr_byte1, instr_byte2);
            }
            break;

        default:
            unknown_instruction(instr_byte1, instr_byte2);
        }
    }

    return 0;
}