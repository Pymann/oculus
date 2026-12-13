#include <stddef.h>
#include <string.h>

struct session {
    int id;
    char user[16];
    long started;
};

/* clears from user to the end of the structure */
void member_reset(struct session *item)
{
    (void)memset(&item->user, 0, sizeof *item - offsetof(struct session, user));
}
