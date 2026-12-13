#include <cstdio>

void lambda_echo(std::FILE *stream)
{
    char line[80];
    auto report = [&line]() { (void)std::puts(line); };
    if (std::fgets(line, sizeof line, stream) == nullptr) {
        report();
    }
}
