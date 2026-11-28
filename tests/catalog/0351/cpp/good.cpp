#include <array>

int main(int argc, char *argv[])
{
    int result = 1;
    try {
        const std::array<int, 16> samples{};
        result = argc + samples[0] + (argv[0] != nullptr ? 0 : 1);
    } catch (...) {
        result = 1;
    }
    return result;
}
