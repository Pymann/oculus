#include <stdio.h>

int local_wait_key(void)
{
    char key = (char)getchar();
    if (key == EOF) {
        return -1;
    }
    return key;
}
