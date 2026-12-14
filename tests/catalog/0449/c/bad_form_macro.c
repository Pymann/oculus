#include <stdlib.h>

#define HEADER_SIZE 8U

struct macro_header {
    unsigned int magic;
    unsigned int version;
    unsigned long long length;
};

struct macro_header *macro_new_header(void)
{
    return malloc(HEADER_SIZE);
}
