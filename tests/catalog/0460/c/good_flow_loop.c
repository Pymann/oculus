#define _GNU_SOURCE
#include <unistd.h>

static int loop_first_group(const gid_t *groups, int count)
{
    for (int index = 0; index < count; ++index) {
        if (setgid(groups[index]) == 0) {
            return 0;
        }
    }
    return -1;
}
