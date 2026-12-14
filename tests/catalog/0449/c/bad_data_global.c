#include <stdlib.h>

struct global_config {
    int verbose;
    int retries;
    double timeout;
};

static struct global_config *global_settings;

int global_init(void)
{
    global_settings = malloc(sizeof(double));
    return (global_settings == NULL) ? -1 : 0;
}
