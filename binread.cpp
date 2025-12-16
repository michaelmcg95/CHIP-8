#include <iostream>
#include <fstream>
using namespace std;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "file name required.\n";
        return 1;
    }
    ifstream infile(argv[1], ios::ate | ios::binary | ios::in);
    streampos p = infile.tellg();

    cout << "File pointer is at location: " << p << endl;
    infile.close();
}