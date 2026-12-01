#include <threads.h>

static tss_t name_key;
static char fallback[] = "main";

/* the stored value is not owned: no destructor needed */
int setup(void)
{
    int result = tss_create(&name_key, NULL);
    if (result == thrd_success) {
        result = tss_set(name_key, fallback);
    }
    return result;
}
