#include <cstring>

void plain_name(void (*show)(const char *))
{
    char name[4];
    std::strcpy(name, "oculus");
    show(name);
}
