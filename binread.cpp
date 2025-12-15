#include <iostream>
#include <fstream>

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "file name required.\n";
        return 1;
    }
    std::ifstream infile;
}