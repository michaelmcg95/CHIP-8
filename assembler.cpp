#include "chip8.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <map>
#include <vector>
#include <sstream>

#define COMMENT_CHAR ';'
#define DELIMS " \t\n"

// offset in ram where address will be inserted when label is resolved
struct pending_addr {
    uint16_t offset;
    std::string label;
};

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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " FILENAME\n";
        return 1;
    }

    uint16_t curr_addr = PROG_START;
    std::map<std::string, uint16_t> labels;
    std::vector<pending_addr> pending_addresses;
    char* line = NULL;
    char* token = NULL;
    char* comment_begin = NULL;
    size_t n;

    FILE* asmfile = fopen(argv[1], "r");
    while (getline(&line, &n, asmfile) != -1) {
        std::cout << line;
        // remove comments
        comment_begin = strchr(line, COMMENT_CHAR);
        if (comment_begin != NULL) {
            *comment_begin = '\0';
        }

        // get first token
        token = strtok(line, DELIMS);
        // skip blank lines
        if (token == NULL) {
            continue;
        }

        // check if token is label
        int token_len = strlen(token);
        if (token[token_len - 1] == ':') {
            token[token_len - 1] = '\0';
            if (is_valid_identifier(token)) {
                std::string lbl = std::string(token);
                labels[lbl] = curr_addr;
                std::cout << "label " << lbl << " = " << labels[lbl] << std::endl;
            } else {
                std::cerr << "Error: invalid identifier " << token << std::endl;
                return EXIT_FAILURE;
            }
        } else if (strcmp(token, "byte") == 0) {
            int num_bytes = 0;
            while((token = strtok(NULL, " \t\n,")) != NULL) {
                //TODO WRITE this byte to the output binary
                //TODO allow other bases, signed data, and word sizes
                uint8_t byte = strtol(token, NULL, 16);
                ++num_bytes;
            }
            curr_addr += num_bytes;
        } else if (strcmp(token, "clrscr") == 0) {
            std::cout << "clear screen" << std::endl;
            // write 00e0
        } else if (strcmp(token, "jump") == 0) {
            char* jump_target = strtok(NULL, DELIMS);
            if (jump_target == NULL) {
                std::cerr << "Error: no jump target provided\n";
                return EXIT_FAILURE;
            }
            uint16_t addr = 0;
            if (is_valid_identifier(jump_target)) {
                // fill in jump target when label address known
                pending_addr p_addr;
                p_addr.offset = curr_addr;
                p_addr.label = jump_target;
                pending_addresses.push_back(p_addr);
            }
            addr = strtol(jump_target, NULL, 16);
            // TODO validate address
            //TODO write 0x1NNN to binary
        } else if (strcmp(token, "set") == 0) {
            char* reg = strtok(NULL, DELIMS);
            int reg_num;
            int val_num;
            if (reg == NULL) {
                std::cerr << "Error: no register provided\n";
                return EXIT_FAILURE;
            }
            if (strlen(reg) == 2 && tolower(reg[0]) == 'v' && isxdigit(reg[1])) {
                reg_num = strtol(reg + 1, NULL, 16);
            } else {
                std::cerr << "Error: invalid register\n";
                return EXIT_FAILURE;
            }

            char* val = strtok(NULL, DELIMS);
            if (val == NULL) {
                std::cerr << "Error: no value provided\n";
                return EXIT_FAILURE;
            }
            std::stringstream ss{std::string(val)};
            ss << std::hex;
            ss >> val_num;
            if (ss.fail()) {
                std::cerr << "Error: invalid number " << val << "\n";
                return EXIT_FAILURE;
            }
            // TODO detect base of number
            std::cout << "set reg" << reg_num << " to " << val_num << std::endl;
        }
    }

    free(line);
    fclose(asmfile);
}