#include <cstdio>

static void log_copy(const char *what)
{
    std::printf("copied %s\n", what);
}

struct Packet {
    Packet() = default;
    Packet(const Packet &other) : length(other.length) { log_copy("packet"); }
    int length = 0;
};
