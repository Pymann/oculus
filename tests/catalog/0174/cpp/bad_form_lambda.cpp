#include <stdio.h>

void lambda_copy(const char *path)
{
    auto run = [path]() {
        FILE *input = fopen(path, "r");
        FILE *output = fopen(path, "w");
        if (output != nullptr) {
            fclose(output);
        }
        if (input != nullptr) {
            fclose(input);
        }
    };
    run();
}
