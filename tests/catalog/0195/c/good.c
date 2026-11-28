typedef void (*handler_t)(int code);

void on_error(int code);

static handler_t current(void)
{
    return &on_error;
}

static void report(void)
{
    on_error(1);
}
