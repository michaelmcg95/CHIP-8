#include "chip8.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <map>
#include <vector>
#include <sstream>
#include <stdexcept>

#define COMMENT_CHAR ';'
#define DELIMS " \t\n,"

#define ADDR_HIGH_BYTE(ADDR) (((ADDR) & 0x0F00) >> 8)
#define ADDR_LOW_BYTE(ADDR) (ADDR) & 0xFF

// offset in program where address will be inserted when label is resolved
struct Pending_Addr {
    uint16_t offset;
    std::string label;
};

class Assembler_Error : std::exception {
private:
    std::string msg;
public:
    Assembler_Error(const char* msg) : msg(std::string(msg)) {}
    Assembler_Error(const std::string &msg) : msg(msg) {}
    std::string what() {
        return msg;
    }
};

// copy 12-bit address into instruction
void copy_addr(uint8_t* instr, uint16_t addr) {
    instr[0] |= ADDR_HIGH_BYTE(addr);
    instr[1] = ADDR_LOW_BYTE(addr);
}

// test if token is valid register
bool is_register(char* tok) {
    return strlen(tok) == 2 && tolower(tok[0]) == 'v' && isxdigit(tok[1]);
}

// get a register number from token
uint8_t get_register(char* reg) {
    if (is_register(reg)) {
        return strtol(reg + 1, NULL, 16);
    }
    throw Assembler_Error("Invalid register");
}

// read immediate number from token
// TODO this accepts 5five as a valid number
int get_imm_val(char* token) {
    int num;
    char c;

    // try to read base 10 int
    if (sscanf(token, "%d%c", &num, &c) == 1) {
        return num;
    }
    // try to read base 16 int
    if (sscanf(token, "%x%c", &num, &c) == 1) {
        return num;
    }
    throw Assembler_Error("Invalid immediate number");
}

// tokenize input line
std::vector<char*> tokenize(char* line) {
    std::vector<char*> tokens;
    char* token = strtok(line, DELIMS);
    while (token != NULL) {
        tokens.push_back(token);
        token = strtok(NULL, DELIMS);
    }
    return tokens;
}

// test if string is a valid identifier
bool is_valid_identifier(char* ident) {
    char first_char = ident[0];
    // must not be empty
    if (first_char == '\0') {
        return false;
    }
    // first char is letter or underscore
    if (! std::isalpha(first_char) && first_char != '_') {
        return false;
    }
    // all other chars are letter, digit, or underscore
    for(int i = 0; ident[i] != '\0'; ++i) {
        if (! std::isalnum(ident[i]) && ident[i] != '_') {
            return false;
        }
    }
    return true;
}

//TODO this doesn't work for paths with . or ..
std::string get_outfile_name(char* infile_name) {
    // same name as input asm file, but change extension to ".ch8"
    std::string filename(infile_name);
    size_t pos = filename.find(".");
    if (pos != std::string::npos) {
        filename = filename.substr(0, pos);
    }
    return  filename + ".ch8";
}

// Holds encoded instructions
class Bin_Data {
private:
    uint16_t next_ind;
    uint8_t* bin_data;
    std::vector<Pending_Addr> pending_addresses;
    std::map<std::string, uint16_t> labels;
public:
    Bin_Data(int size)
    : next_ind(0) 
    {
        bin_data = new uint8_t[size];
    }
    ~Bin_Data() {
        delete [] bin_data;
    }

    // copy bytes to binary data array
    void copy_bytes(const uint8_t* bytes, int num) {
        for (int i = 0; i < num; ++i) {
            bin_data[next_ind++] = bytes[i];
        }
    }

    // save offset to write address when label is resolved
    // TODO save the line for error msg if label not found
    void save_pending_address(const char* label) {
        Pending_Addr pending_addr;
        pending_addr.offset = next_ind;
        pending_addr.label = std::string(label);
        pending_addresses.push_back(pending_addr);
    }

    // map label to address
    void map_label_to_addr(const char* label) {
        std::string lbl(label);
        labels[lbl] = next_ind + PROG_START;
    }

    // write data to file
    void write_file(const std::string &filename) {
        std::ofstream binfile(filename, std::ios::binary | std::ios::out);
        binfile.write((char*) bin_data, next_ind);
        binfile.close();
    }

    // look up the address of a label
    uint16_t look_up_label(const std::string &label) {
        return labels[label];
    }

    // fill in addresses given by labels
    void resolve_labels() {
        uint16_t address;
        for (const Pending_Addr &pending_addr : pending_addresses) {
            try {
                address = labels.at(pending_addr.label);
            } catch (std::out_of_range &) {
                throw std::out_of_range("Label not found: " + pending_addr.label);
            }

            copy_addr(bin_data + pending_addr.offset, address);
        }
    }
};

class Assembler {
private:
    char* filename;
    char* line;
    int line_num;
    std::string linecopy;
    FILE* asmfile;
    Bin_Data bin_data;
    std::vector<char*> tokens;
    uint8_t instr[2];

public:
    Assembler()
    : line(NULL),
      line_num(1),
      asmfile(NULL),
      bin_data(RAM_SIZE - PROG_START) {}

    ~Assembler() {
        free(line);
        if (asmfile != NULL) {
            fclose(asmfile);
        }
    }

    // check that input has enough tokens
    void require_tokens(int num_tokens_required) {
        int num_tokens = tokens.size();
        if (num_tokens < num_tokens_required) {
            throw Assembler_Error("Missing operand");
        } else if (num_tokens > num_tokens_required) {
            throw Assembler_Error("Too many operands");
        }
    }

    // insert X and Y register numbers into instruction
    void insert_regs(uint8_t byte1, uint8_t byte2) {
        require_tokens(3);
        uint8_t reg_x = get_register(tokens[1]);
        uint8_t reg_y = get_register(tokens[2]);
        instr[0] = byte1 | reg_x;
        instr[1] = byte2 | (reg_y << 4);
    }

    // insert X register number into instruction
    void insert_reg(uint8_t byte1, uint8_t byte2) {
        require_tokens(2);
        instr[0] = byte1 | get_register(tokens[1]);
        instr[1] = byte2;
    }

    std::string get_error_line() {
        return std::to_string(line_num) + ": " + linecopy;
    }

    // convert instruction to chip-8 VM code
    void assemble_instruction() {
        uint8_t dest_reg;
        uint16_t imm_addr;
        int num_tokens = tokens.size();
        char* dest = NULL;
        char* src = NULL;
        char* op = tokens[0];
        char dummy_token[] = "v0";
        if (num_tokens > 1) {
            dest = tokens[1];
        }
        if (num_tokens > 2) {
            src = tokens[2];
        }
        if (strcmp(op, "clrscr") == 0) {
            // 00E0 clear screen
            instr[0] = 0x00;
            instr[1] = 0xE0;
        } else if (strcmp(op, "ret") == 0) {
            // 00EE return from subroutine call
            instr[0] = 0x00;
            instr[1] = 0xEE;
        } else if (strcmp(op, "call") == 0) {
            // 2NNN call subroutine
            require_tokens(2);
            char* sub_addr = dest;
            imm_addr = 0;
            if (is_valid_identifier(sub_addr)) {
                // address is label
                bin_data.save_pending_address(sub_addr);
            } else {         
                // immediate address
                imm_addr = get_imm_val(sub_addr);
            }
            instr[0] = 0x20;
            copy_addr(instr, imm_addr);
        } else if (strcmp(op, "jump") == 0 || strcmp(op, "jo") == 0) {
            // 1NNN jump and BNNN jump with offset
            require_tokens(2);
            char* jump_target = dest;
            imm_addr = 0;
            if (is_valid_identifier(jump_target)) {
                // jump target is label
                bin_data.save_pending_address(jump_target);
            } else {         
                // jump target is immediate address
                imm_addr = get_imm_val(jump_target);
            }
            if (strcmp(op, "jo") == 0) {
                instr[0] = 0xB0;
            } else {
                instr[0] = 0x10;
            }
            copy_addr(instr, imm_addr);
        } else if (strcmp(op, "se") == 0) {
            // skip if equal
            dest_reg = get_register(dest);
            if (is_register(src)) {
                // 5XY0 second operand is register
                insert_regs(0x50, 0x00);
            } else {
                // 3XNN second operand is immediate
                instr[0] = 0x30 | dest_reg;
                instr[1] = get_imm_val(src);
            }
        } else if (strcmp(op, "sne") == 0) {
            // skip if not equal
            dest_reg = get_register(dest);
            if (is_register(src)) {
                // 9XY0 second operand is register
                instr[0] = 0x90 | dest_reg;
                instr[1] = (get_register(src) << 4) | 0x00;
            } else {
                // 4XNN second operand is immediate
                instr[0] = 0x40 | dest_reg;
                instr[1] = get_imm_val(src);
            }

        } else if (strcmp(op, "set") == 0) {
            require_tokens(3);
            if (strcmp(dest, "i") == 0) {
                // ANNN set index register
                imm_addr = 0;
                if (is_valid_identifier(src)) {
                    // source is label
                    bin_data.save_pending_address(src);
                } else {
                    // source is immediate address
                    imm_addr = get_imm_val(src);
                }
                instr[0] = 0xA0;
                copy_addr(instr, imm_addr);
            } else if (strcmp(dest, "timer") == 0) {
                // FX15 set delay timer to VX
                instr[0] = 0xF0 | get_register(src);
                instr[1] = 0x15;
            } else if (strcmp(dest, "stimer") == 0) {
                // FX18 set sound timer to VX
                instr[0] = 0xF0 | get_register(src);
                instr[1] = 0x18;
            } else if (is_register(src)) {
                // 8XY0 set VX to VY
                insert_regs(0x80, 0x00);
            } else if (strcmp(src, "timer") == 0) {
                // FX07 set VX to value of delay timer
                instr[0] = 0xF0 | get_register(dest);
                instr[1] = 0x07;
            } else {
                // 6XNN set register VX to NN
                instr[0] = 0x60 | get_register(dest);
                instr[1] = get_imm_val(src);
            }
        } else if (strcmp(op, "sub") == 0) {
            // 8XY5 subtract VY from VX
            insert_regs(0x80, 0x05);
        } else if (strcmp(op, "subn") == 0) {
            // 8XY7 set VX =  VY - VX (subtract and negate)
            insert_regs(0x80, 0x07);
        } else if (strcmp(op, "add") == 0) {
            require_tokens(3);
            if (strcmp(dest, "i") == 0) {
                // FX1E add to index register
                instr[0] = 0xF0 | get_register(src);
                instr[1] = 0x1E;
            } else if (is_register(src)) {
                // 8XY4 add reg Y to reg X
                insert_regs(0x80, 0x04);
            } else {
                // 7XNN add NN to reg X
                instr[0] = 0x70 | get_register(dest);
                instr[1] = get_imm_val(src);
            }
        } else if (strcmp(op, "or") == 0) {
            // 8XY1 bitwise OR
            insert_regs(0x80, 0x01);
        } else if (strcmp(op, "and") == 0) {
            // 8XY2 bitwise AND
            insert_regs(0x80, 0x02);
        } else if (strcmp(op, "xor") == 0) {
            // 8XY3 bitwise xor
            insert_regs(0x80, 0x03);
        } else if (strcmp(op, "shr") == 0) {
            // 8XY6 shift right
            if (num_tokens == 2) {
                tokens.push_back(dummy_token);
            }
            insert_regs(0x80, 0x06);
        } else if (strcmp(op, "shl") == 0) {
            // 8XYE shift left
            if (num_tokens == 2) {
                tokens.push_back(dummy_token);
            }
            insert_regs(0x80, 0x0E);
        } else if (strcmp(op, "rand") == 0) {
            require_tokens(3);
            instr[0] = 0xC0 | get_register(dest);
            instr[1] = get_imm_val(src);
        } else if (strcmp(op, "getkey") == 0) {
            insert_reg(0xF0, 0x0A);
        } else if (strcmp(op, "putsprite") == 0) {
            require_tokens(4);
            uint8_t x, y, n;
            x = get_register(tokens[1]);
            y = get_register(tokens[2]);
            n = get_imm_val(tokens[3]) & 0x0F;
            instr[0] = 0xD0 | x;
            instr[1] = (y << 4) | n;
        } else if (strcmp(op, "sk") == 0) {
            // EX9E skip if key down
            insert_reg(0xF0, 0x9E);
        } else if (strcmp(op, "snk") == 0) {
            // EXA1 skip if key not down
            insert_reg(0xF0, 0xA1);
        } else if (strcmp(op, "font") == 0) {
            // FX29 set index reg to address of font character
            insert_reg(0xF0, 0x29);
        } else if (strcmp(op, "bcd") == 0) {
            // FX33 Binary coded decimal conversion
            insert_reg(0xF0, 0x33);
        } else if (strcmp(op, "store") == 0) {
            // FX55 Store registers to memory
            require_tokens(2);
            instr[0] = 0xF0 | get_imm_val(tokens[1]);
            instr[1] = 0x55;
        } else if (strcmp(op, "load") == 0) {
            // FX65 Load registers from memory
            require_tokens(2);
            instr[0] = 0xF0 | get_imm_val(tokens[1]);
            instr[1] = 0x65;
        } else {
            throw Assembler_Error("Unrecognized instruction");
        }
        // write instruction to program
        bin_data.copy_bytes(instr, 2);
    }

    void assemble(char* filename) {
        uint32_t num_tokens;
        char* token = NULL;
        char* comment_begin = NULL;
        size_t n;
        asmfile = fopen(filename, "r");
        if (asmfile == NULL) {
            throw std::invalid_argument("cannot open " + std::string(filename));
        }

        for (; getline(&line, &n, asmfile) != -1; ++line_num) {
            // std::cout << line;
            // remove comments
            comment_begin = strchr(line, COMMENT_CHAR);
            if (comment_begin != NULL) {
                *comment_begin = '\0';
            }

            // save copy of line for error messages
            linecopy = std::string(line);

            tokens = tokenize(line);
            num_tokens = tokens.size();

            // skip blank lines
            if (num_tokens == 0) {
                continue;
            }
            token = tokens[0];
            int token_len = strlen(token);
            if (token[token_len - 1] == ':') {
                // label
                token[token_len - 1] = '\0';
                if (is_valid_identifier(token)) {
                    bin_data.map_label_to_addr(token);
                    // std::cout << "label " << token << " = " << bin_data.look_up_label(std::string(token)) << std::endl;
                } else {
                    throw Assembler_Error("invalid identifier");
                }
            } else if (strcmp(token, "byte") == 0) {
                // data bytes
                uint32_t num_bytes = num_tokens - 1;
                uint8_t* bytes = new uint8_t[num_bytes];
                for (uint32_t i = 0; i < num_bytes; ++i) {
                    bytes[i] = strtol(tokens[i + 1], NULL, 16);
                }
                bin_data.copy_bytes(bytes, num_bytes);
                delete [] bytes;
            } else {
                assemble_instruction();
            }
        }
        bin_data.resolve_labels();
        bin_data.write_file(get_outfile_name(filename));
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " FILENAME\n";
        return 1;
    }

    Assembler my_asm = Assembler();
    
    try {
        my_asm.assemble(argv[1]);
    } catch (Assembler_Error &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        std::cerr << my_asm.get_error_line();
        exit(1);
    } catch (std::exception &e) {
        std::cerr << "Error: " << e.what() << std::endl;
        exit(1);
    }
}