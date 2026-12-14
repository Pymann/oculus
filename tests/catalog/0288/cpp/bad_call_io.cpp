#include <iostream>

struct Message {
    Message() = default;
    Message(Message &&other) noexcept : code(other.code) { std::cout << "moved\n"; }
    int code = 0;
};
