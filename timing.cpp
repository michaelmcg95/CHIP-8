#include <iostream>
#include <ctime>

// test for getting system time
int main() {
    struct timespec tp;
    if (clock_gettime(CLOCK_REALTIME, &tp) < 0) {
        std::cout << "Error getting system time" << std::endl;
    }
    std::cout << tp.tv_sec << ' ' << tp.tv_nsec << std::endl;
        if (clock_gettime(CLOCK_REALTIME, &tp) < 0) {
        std::cout << "Error getting system time" << std::endl;
    }
    std::cout << tp.tv_sec << ' ' << tp.tv_nsec << std::endl;
    return 0;
}
