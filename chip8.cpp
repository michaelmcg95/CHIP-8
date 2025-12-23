#include "chip8.h"
#include "io_sdl.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " FILENAME\n";
        return 1;
    }

    // initialize "hardware"
    uint8_t ram[RAM_SIZE];
    uint8_t regs[16];
    uint16_t pc = PROG_START;
    uint16_t index_reg;
    uint8_t screen[VIRT_SCREEN_HEIGHT * VIRT_SCREEN_WIDTH] = {0};
    uint8_t delay_timer = 0;
    uint8_t sound_timer = 0;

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
        std::cerr << "Error reading file\n";
        return 1;
    }
    prog_file.close();

    std::cout.fill('0');
    uint8_t width, height, x_coord, y_coord, flipped_bit, key;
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
        // uint8_t imm_num = instr_byte2;
        uint16_t imm_addr = IMM_ADDR(instr_byte1, instr_byte2);
        // std::cout << std::hex << std::setw(2) << (int) instr_byte1 
        //           << std::setw(2) <<(int) instr_byte2 << std::endl;
        // execute the instruction
        switch (high_nib) {
        case 0:
            if (instr_byte2 == 0xE0) {
                // clear screen
                memset(screen, 0, sizeof(screen));
                io.clear_screen();
                wait_next_frame = true;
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
        
        case 0xF:
            switch (instr_byte2) {
            case 0x0A:
                key = io.get_chip8_key();
                if (key == NO_KEY_READY) {
                    // repeat instruction until key is pressed
                    pc -= 2;
                    wait_next_frame = true;
                } else {
                    regs[reg_x] = key;
                }
                break;
            default:
                std::cerr << "unknown instruction " << (int) instr_byte1 << (int) instr_byte2;
            }
            break;

        default:
            // unrecognized instruction
            std::cerr << "unknown instruction " << (int) instr_byte1 << (int) instr_byte2;
        }
    }

    return 0;
}