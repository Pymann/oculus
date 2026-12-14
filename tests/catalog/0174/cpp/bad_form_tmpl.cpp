#include <stdio.h>

template <typename Name>
int tmpl_rewrite(const Name &name)
{
    FILE *input = fopen(name, "rb");
    if (input == nullptr) {
        return -1;
    }
    FILE *output = fopen(name, "wb");
    if (output != nullptr) {
        fclose(output);
    }
    return fclose(input);
}

int tmpl_use()
{
    return tmpl_rewrite("cache.bin");
}
