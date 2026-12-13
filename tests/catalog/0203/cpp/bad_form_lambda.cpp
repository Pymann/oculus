#include <cstring>

void lambda_copy(void (*show)(const char *))
{
    char code[6];
    auto fill = [&code]() { std::strcpy(code, "default"); };
    fill();
    show(code);
}
