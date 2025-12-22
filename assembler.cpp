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
struct pending_addr {
    uint16_t offset;
    std::string label;
};

class Assembler_Error : std::exception {
private:
    const char* msg;
public:
    Assembler_Error(const char* msg) : msg(msg) {}
    Assembler_Error(std::string msg) : msg(msg.c_str()) {}
    const char* what() {
        return msg;
    }
};

// Holds encoded instructions
class Bin_Data {
private:
    uint16_t next_ind;
    uint8_t* bin_data;
    std::vector<pending_addr> pending_addresses;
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
    void save_pending_address(const char* label) {
        pending_addr p_addr;
        p_addr.offset = next_ind;
        p_addr.label = std::string(label);
        pending_addresses.push_back(p_addr);
    }

    // map label to address
    void map_label_to_addr(const char* label) {
        std::string lbl(label);
        labels[lbl] = next_ind + PROG_START;
    }

    // write data to file
    void write_file(std::string filename) {
        std::ofstream binfile(filename, std::ios::binary | std::ios::out);
        binfile.write((char*) bin_data, next_ind);
        binfile.close();
    }

    // look up the address of a label
    uint16_t look_up_label(std::string label) {
        return labels[label];
    }
};

// copy 12-bit address into instruction
void copy_addr(uint8_t* instr, uint16_t addr) {
    instr[0] |= ADDR_HIGH_BYTE(addr);
    instr[1] = ADDR_LOW_BYTE(addr);
}

// get a register number from token
uint8_t get_register(char* reg) {
    if (reg == NULL ) {
        throw Assembler_Error("Missing register");
    }
    if (strlen(reg) == 2 && tolower(reg[0]) == 'v' && isxdigit(reg[1])) {
        return strtol(reg + 1, NULL, 16);
    }
    throw Assembler_Error("Invalid register");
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

std::string get_outfile_name(char* infile_name) {
    // same name as input asm file, but change extension to ".ch8"
    std::string filename(infile_name);
    size_t pos = filename.find(".");
    if (pos != std::string::npos) {
        filename = filename.substr(0, pos);
    }
    return  filename + ".ch8";
}

class Assembler {
private:
    char* filename;
    char* line;
    std::string linecopy;
    FILE* asmfile;
    int line_num;

public:
    Assembler()
    : line(NULL),
      line_num(1),
      asmfile(NULL) {}

    ~Assembler() {
        free(line);
        if (asmfile != NULL) {
            fclose(asmfile);
        }
    }

    std::string get_error_line() {
        return std::to_string(line_num) + ": " + linecopy;
    }

    void assemble(char* filename) {
        uint32_t num_tokens;
        Bin_Data bin_data(RAM_SIZE - PROG_START);
        std::vector<char*> tokens;
        char* token = NULL;
        char* comment_begin = NULL;
        size_t n;
        uint8_t instr[2];
        asmfile = fopen(filename, "r");
        if (asmfile == NULL) {
            throw std::invalid_argument("cannot open " + std::string(filename));
        }

        for (; getline(&line, &n, asmfile) != -1; ++line_num) {
            std::cout << line;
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
                    std::cout << "label " << token << " = " << bin_data.look_up_label(std::string(token)) << std::endl;
                } else {
                    throw Assembler_Error("invalid identifier");
                }
            } else if (strcmp(tokens[0], "byte") == 0) {
                // data bytes
                uint32_t num_bytes = num_tokens - 1;
                uint8_t* bytes = new uint8_t[num_bytes];
                for (uint32_t i = 0; i < num_bytes; ++i) {
                    bytes[i] = strtol(tokens[i + 1], NULL, 16);
                }
                bin_data.copy_bytes(bytes, num_bytes);
                delete [] bytes;
            } else {
                //instruction
                if (strcmp(tokens[0], "clrscr") == 0) {
                    // 00E0 clear screen
                    instr[0] = 0x00;
                    instr[1] = 0xE0;
                } else if (strcmp(tokens[0], "jump") == 0) {
                    // 1NNN jump
                    if (num_tokens < 2) {
                        throw Assembler_Error("no jump target provided");
                    }
                    char* jump_target = tokens[1];
                    uint16_t imm_addr = 0;
                    if (is_valid_identifier(jump_target)) {
                        // jump target is label
                        bin_data.save_pending_address(jump_target);
                    } else {
                        // jump target is immediate address
                        // TODO validate address
                        imm_addr = strtol(jump_target, NULL, 16);
                    }
                    instr[0] = 0x10;
                    copy_addr(instr, imm_addr);
                    std::cout << std::hex << jump_target << " "  << imm_addr << "  " << "jump instr: " << (int) instr[0] << " " << (int) instr[1] << std::endl;
                } else if (strcmp(tokens[0], "set") == 0) {
                    if (num_tokens < 3) {
                        throw Assembler_Error("missing operand");
                    }
                    char* dest = tokens[1];
                    char* src = tokens[2];
                    if (strcmp(dest, "i") == 0) {
                        // ANNN set index register
                        uint16_t imm_addr = 0;
                        if (is_valid_identifier(src)) {
                            // source is label
                            bin_data.save_pending_address(src);
                        } else {
                            // TODO validate address
                            // source is immediate address
                            imm_addr = strtol(src, NULL, 16);
                        }
    
                        instr[0] = 0xA0;
                        copy_addr(instr, imm_addr);
                        std::cout << std::hex << src << " "  << imm_addr << "  " << "set i instr: " << (int) instr[0] << " " << (int) instr[1] << std::endl;
                    } else {
                        // 6XNN set register VX to NN
                        uint8_t reg = get_register(dest);
                        // TODO detect base of number
                        // TODO validate number
                        int imm_val = strtol(src, NULL, 16);
                        instr[0] = 0x60 | reg;
                        instr[1] = imm_val;
        
                        std::cout << "set reg " << (int) reg << " to " << imm_val << std::endl;
                    }
                }  else if (strcmp(tokens[0], "add") == 0) {
                    int imm_val;
                    if (num_tokens < 3) {
                        throw Assembler_Error("missing operand");
                    }
                    char* dest = tokens[1];
                    char* src = tokens[2];
                    uint8_t dest_reg = get_register(dest);
                    // determine if second operand is reg or immediate
                    try {
                        // 8XY4 add reg Y to reg X
                        uint8_t src_reg = get_register(src);
                        instr[0] = 0x80 | dest_reg;
                        instr[1] = 0x04 | (src_reg << 4);
                        std::cout << "add V" << (int) dest_reg << ", V"  << (int) src_reg <<std::endl;
                    } catch (Assembler_Error &e) {
                        // 7XNN add NN to reg X
                        std::stringstream ss{std::string(src)};
                        ss << std::hex;
                        ss >> imm_val;
                        if (ss.fail()) {
                            throw Assembler_Error("invalid number " + std::to_string(imm_val));
                        }
                        // TODO detect base of number
                        instr[0] = 0x70 | dest_reg;
                        instr[1] = imm_val;
                    }
                } else {
                    throw Assembler_Error("Unrecognized instruction");
                }
                bin_data.copy_bytes(instr, 2);
            }
        }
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
    } catch (std::invalid_argument &e) {
        std::cerr << e.what() << std::endl;
    }
}