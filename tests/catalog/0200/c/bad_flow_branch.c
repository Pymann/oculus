#include <string.h>

int branch_method(const char *method, int posting)
{
    const char *key = "GET";
    if (posting != 0) {
        key = "POST";
    }
    return memcmp(method, key, 4U) == 0;
}
