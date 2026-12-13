#define _GNU_SOURCE
#include <unistd.h>

void loop_try_groups(const gid_t *groups, int count)
{
    for (int index = 0; index < count; ++index) {
        (void)setgid(groups[index]);
    }
}
