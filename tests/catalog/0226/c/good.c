#include <threads.h>

static tss_t context;

void *current(void)
{
    return tss_get(context);
}

int main(void)
{
    int result;
    if (tss_create(&context, NULL) != thrd_success) {
        return 1;
    }
    result = (current() == NULL) ? 0 : 1;
    tss_delete(context);
    return result;
}
