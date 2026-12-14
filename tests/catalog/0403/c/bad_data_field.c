#include <stdlib.h>
#include <threads.h>

struct field_log {
    tss_t line_key;
    size_t line_size;
};

static struct field_log field_log_state = { .line_size = 120U };

int field_init(void)
{
    return tss_create(&field_log_state.line_key, NULL);
}

int field_attach(void)
{
    return tss_set(field_log_state.line_key, malloc(field_log_state.line_size));
}
