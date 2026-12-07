// OC-0195: the manipulators of the standard library are handed to << without
// a call by design.
#include <iostream>

int main() {
    std::cout << "value " << std::hex << 42 << std::endl;
    std::cout << std::dec << 7 << std::flush;
    return 0;
}
