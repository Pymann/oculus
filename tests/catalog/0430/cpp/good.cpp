#include <iostream>
#include <string>

void echo_lines(std::istream &input)
{
    std::string line;
    while (std::getline(input, line)) {
        std::cout << line << '\n';
    }
}
